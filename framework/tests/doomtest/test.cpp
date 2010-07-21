
#include <framework/base/fix.h>
#include <framework/base/libc.h>
#include <framework/base/string.h>
#include <framework/base/random.h>
#include <framework/base/system.h>
#include <framework/base/timer.h>
#include <framework/base/stepinfo.h>
#include <framework/math/mathutil.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>
#include <framework/math/plane.h>
#include <framework/math/linesegment.h>
#include <framework/math/intersect.h>
#include <framework/input/inputkit.h>
#include <framework/render/image.h>
#include <framework/render/color.h>
#include <framework/system/thread.h>
#include "display.h"

#include "world.h"

const int ANGLE_0		= 0;
const int ANGLE_90		= 1024;
const int ANGLE_180		= 2*ANGLE_90;
const int ANGLE_270		= 3*ANGLE_90;
const int ANGLE_360		= 4*ANGLE_90;
const int ANGLE_BITMASK = ANGLE_360-1;

F_FORCEINLINE fix32 DSin(int Angle) { return fix32(FSin(Angle * (F_FP32_PI2/ANGLE_360))); }
F_FORCEINLINE fix32 DCos(int Angle) { return fix32(FCos(Angle * (F_FP32_PI2/ANGLE_360))); }
F_FORCEINLINE fix32 DTan(int Angle) { return fix32(FTan(Angle * (F_FP32_PI2/ANGLE_360))); }

const int VP_WIDTH		= 500;
const int VP_HEIGHT		= 500;
const int VP_VFOV		= ANGLE_90;
const int VP_HFOV		= VP_VFOV * VP_WIDTH / VP_HEIGHT;
const fix32 VP_ASPECT	= fp32(VP_WIDTH) / fp32(VP_HEIGHT);

const int WALLSCALE		= VP_HEIGHT;// * VP_VFOV/VP_HFOV;
const fix32	FOVSCALE	= 256 * DTan(VP_HFOV/2) / VP_WIDTH; // Scale by 256 for better precision

typedef FVector2<fix32> fvec2;
typedef FVector3<fix32> fvec3;

class Texture_t
{
public:
	void Load(const char *pFilename)
	{
		FImage Image;
		if (Image.Load(pFilename))
		{
			m_Width = Image.GetWidth();
			m_Height = Image.GetHeight();
			m_pData = FNew uint32 [m_Width * m_Height];

			for (int y = 0; y < m_Height; y++)
			{
				for (int x = 0; x < m_Width; x++)
				{
					FColor c = Image.GetPixel(y, x);
					m_pData[y*m_Width+x] = c.GetARGB32();
				}
			}
		}
	}

	int16 m_Width;
	int16 m_Height;
	uint32* m_pData;
};

struct RasterPlane_t
{
	fix32 m_Height;
	int16 m_iTexture;
	int16 m_XMin;
	int16 m_XMax;
	int16 m_YMin[VP_WIDTH];
	int16 m_YMax[VP_WIDTH];

	RasterPlane_t()
	{
		m_XMin = VP_WIDTH+1;
		m_XMax = -1;

		for (int i = 0; i < VP_WIDTH; i++)
		{
			m_YMin[i] = VP_HEIGHT+1;
			m_YMax[i] = -1;
		}
	}
};

struct ViewTransform_t
{
	fvec2 m_Position;
	int32 m_Angle;
	fix32 m_AngleSin;
	fix32 m_AngleCos;

	void Precalc()
	{
		m_AngleSin = DSin(m_Angle);
		m_AngleCos = DCos(m_Angle);
	}

	fvec2 Transform(const fvec2& WorldPos) const
	{
		fvec2 p = WorldPos - m_Position;

		return fvec2(
			m_AngleCos*p.x - p.y*m_AngleSin,
			m_AngleCos*p.y + p.x*m_AngleSin);
	}
};

class RenderContext_t
{
public:
	RenderContext_t() : m_Heap(F_KILOBYTE(128))
	{
		m_Angle = 0;
		m_Shearing = 0;
	}

	void InitFrame()
	{
		m_Heap.Rewind();
		m_Planes.Clear();
	}

	void AddPlaneSpan(int iColumn, int y0, int y1, int iTexture, fix32 Height)
	{
		RasterPlane_t* pPlane = 0x0;

		//for (int i = m_Planes.GetSize(); i--;)
		for (int i = 0; i < m_Planes.GetSize(); i++)
		{
			RasterPlane_t* pPlane2 = m_Planes[i];
			if (pPlane2->m_Height == Height &&
				pPlane2->m_iTexture == iTexture &&
				(pPlane2->m_YMax[iColumn] < pPlane2->m_YMin[iColumn] || 
				pPlane2->m_YMax[iColumn] == y0 ||
				pPlane2->m_YMin[iColumn] == y1))
			{
				pPlane = pPlane2;
				break;
			}
		}

		if (!pPlane)
		{
			pPlane = m_Heap.New<RasterPlane_t>();
			pPlane->m_Height = Height;
			pPlane->m_iTexture = iTexture;
			m_Planes.PushBack(pPlane);
		}

		pPlane->m_YMin[iColumn] = FMin(pPlane->m_YMin[iColumn], y0);
		pPlane->m_YMax[iColumn] = FMax(pPlane->m_YMax[iColumn], y1);
		pPlane->m_XMin = FMin(pPlane->m_XMin, iColumn);
		pPlane->m_XMax = FMax(pPlane->m_XMax, iColumn);
	}

	FMemHeap_Incremental m_Heap;
	FArrayPOD<RasterPlane_t*> m_Planes;

	fvec3 m_Pos;
	int32 m_Angle;
	int32 m_Shearing;
};

Texture_t g_Textures[8];
Display_t g_Display;

void R_DrawVerticalSpan(int ClipUpper, int ClipLower, int iTexture, int Shade, int x, int y0, int y1, fix32 u, fix32 v0, fix32 v1)
{
	if (y0 >= y1 || y0 >= ClipLower || y1 <= ClipUpper)
		return;

	int TexWidth = g_Textures[iTexture].m_Width;
	int TexHeight = g_Textures[iTexture].m_Height;

	int TexV = v0.n * TexHeight;
	int TexVGrad = (TexHeight * (v1.n - v0.n)) / (y1 - y0);

	if (y0 < ClipUpper)
	{
		TexV = (ClipUpper - y0) * TexVGrad; 
		y0 = ClipUpper;
	}
	if (y1 > ClipLower)
		y1 = ClipLower;

	int RepeatBitmask = TexHeight-1;

	int ModColor = FMax(0, Shade - (TexVGrad >> 8));
	int Stride = VP_WIDTH*4;

	uint32* F_RESTRICT pTexels = g_Textures[iTexture].m_pData + TexWidth*FTrunci(TexWidth * u);
	uint8* F_RESTRICT pScreen = (uint8*)(g_Display.GetBuffer() + y0*VP_WIDTH + x);

	register uint32 Texel;

	for (int i = y1 - y0; i--;)
	{
		Texel = pTexels[(TexV>>FIX32_FRACBITS)&RepeatBitmask];

		//pScreen[0] = (Texel & 0xFF) * ModColor >> 8;
		//pScreen[1] = ((Texel >> 8) & 0xFF) * ModColor >> 8;
		//pScreen[2] = ((Texel >> 16) & 0xFF) * ModColor >> 8;
		*(uint32*)pScreen = Texel;
		pScreen += Stride;
		TexV += TexVGrad;
	}
}

void R_DrawFlat(int iTexture, int Shade, int x, int y0, int y1, fix32 u0, fix32 u1, fix32 v0, fix32 v1)
{
	if (y0 >= y1)
		return;

	int TexWidth = g_Textures[iTexture].m_Width;
	int TexHeight = g_Textures[iTexture].m_Height;

	int TexU = u0.n * TexWidth;
	int TexV = v0.n * TexHeight;
	int TexUGrad = (TexWidth * (u1.n - u0.n)) / (y1 - y0);
	int TexVGrad = (TexHeight * (v1.n - v0.n)) / (y1 - y0);

	int RepeatBitmask = TexHeight-1;
	int Stride = VP_WIDTH*4;

	uint32* pTexels = g_Textures[iTexture].m_pData;
	uint8* pScreen = (uint8*)(g_Display.GetBuffer() + y0*VP_WIDTH + x);

	for (int i = y1 - y0; i--;)
	{
		register uint32 Color = pTexels[(TexV>>FIX32_FRACBITS)*TexWidth + (TexU>>FIX32_FRACBITS)];

		*(uint32*)pScreen = Color;

		pScreen += Stride;
		TexU += TexUGrad;
		TexV += TexVGrad;
	}
}

void R_RenderWall(RenderContext_t& RenderContext, const ViewTransform_t& ViewTransform, const Edge_t& Edge, fix32 WyTop, fix32 WyBottom)
{
	const fix32 ZMin = 0.5f;

	// Edge vertices in view-space
	fvec2 Vp0 = ViewTransform.Transform(Edge.m_Vertices[0]);
	fvec2 Vp1 = ViewTransform.Transform(Edge.m_Vertices[1]);

	// Ignore edge if completely behind clipping plane
	if (Vp0.y < ZMin && Vp1.y < ZMin)
		return;

	// Texture coordinate
	fix32 Tu0 = Edge.m_TexU[0];
	fix32 Tu1 = Edge.m_TexU[1];

	// Perform Z-clipping
	if (Vp0.y < ZMin)
	{
		fvec2 d = Vp1 - Vp0;

		Tu0 = Tu0 + (Tu1 - Tu0) * (ZMin - Vp0.y) / (Vp1.y - Vp0.y);
		Vp0.x += (ZMin - Vp0.y) * d.x / d.y;
		Vp0.y = ZMin;
	}
	else if (Vp1.y < ZMin)
	{
		fvec2 d = Vp1 - Vp0;

		Tu1 = Tu1 - (Tu1 - Tu0) * (ZMin - Vp1.y) / (Vp0.y - Vp1.y);
		Vp1.x += (ZMin - Vp1.y) * d.x / d.y;
		Vp1.y = ZMin;
	}

	// Project left and right sides
	fix32 Vz0Rcp = 1 / Vp0.y;
	fix32 Vz1Rcp = 1 / Vp1.y;
	fix32 PxLeft = Vp0.x * Vz0Rcp + 1;
	fix32 PxRight = Vp1.x * Vz1Rcp + 1;

	if (PxRight <= PxLeft || PxLeft < 0 && PxRight < 0 || PxLeft > 2 && PxRight > 2)
		return;

	// Project top and bottom sides
	fix32 PyTopLeft = 1 - WyTop * Vz0Rcp;
	fix32 PyBottomLeft = 1 - WyBottom * Vz0Rcp;
	fix32 PyTopRight = 1 - WyTop * Vz1Rcp;
	fix32 PyBottomRight = 1 - WyBottom * Vz1Rcp;

	//if (PxLeft < 0)
	//{
	//	return;
	//	Tu0 -= PxLeft * (Tu1 - Tu0) / (PxRight - PxLeft); 
	//	PyTopLeft -= PxLeft * (PyTopRight - PyTopLeft) / (PxRight - PxLeft); 
	//	PyBottomLeft -= PxLeft * (PyBottomRight - PyBottomLeft) / (PxRight - PxLeft); 
	//	PxLeft = 0;
	//}
	//if (PxRight > 2)
	//{
	//	return;
	//	fix32 k = PxRight - 2;
	//	Tu1 -= k * (Tu1 - Tu0) / (PxRight - PxLeft); 
	//	PyTopRight -= k * (PyTopRight - PyTopLeft) / (PxRight - PxLeft); 
	//	PyBottomRight -= k * (PyBottomRight - PyBottomLeft) / (PxRight - PxLeft); 
	//	PxRight = 2;
	//}

	// Scale to screen
	PxLeft *= VP_WIDTH/2;
	PxRight *= VP_WIDTH/2;

	// Must cover at least one pixel
	if (PxRight - PxLeft < 1)
		return;

	PyTopLeft *= VP_HEIGHT/2;
	PyTopRight *= VP_HEIGHT/2;
	PyBottomLeft *= VP_HEIGHT/2;
	PyBottomRight *= VP_HEIGHT/2;

	Tu0 *= Vz0Rcp;
	Tu1 *= Vz1Rcp;

	fix32 WidthRcp = 1 / fix32(PxRight - PxLeft);
	fix32 TexVBottom = WyTop - WyBottom;

	fix32 YTop = PyTopLeft;
	fix32 YBottom = PyBottomLeft;
	fix32 YTopGrad = (PyTopRight - PyTopLeft) * WidthRcp;
	fix32 YBottomGrad = (PyBottomRight - PyBottomLeft) * WidthRcp;

	fix32 ZRcp = Vz0Rcp;
	fix32 ZRcpGrad = (Vz1Rcp - Vz0Rcp) * WidthRcp;

	fix32 TexU = Tu0;
	fix32 TexUGrad = (Tu1 - Tu0) * WidthRcp;

	if (PxLeft < 0)
	{
		ZRcp -= PxLeft * ZRcpGrad;
		TexU -= PxLeft * TexUGrad;
		YTop -= PxLeft * YTopGrad;
		YBottom -= PxLeft * YBottomGrad;
		PxLeft = 0;
	}
	if (PxRight > VP_WIDTH)
		PxRight = VP_WIDTH;

	int SxLeft = FTrunci(PxLeft);
	int SxRight = FTrunci(PxRight);
	int iTexture = Edge.m_iLowerTexture;

	for (int x = SxLeft; x < SxRight; x++)
	{
		//ZRcp = Vz0Rcp + (Vz1Rcp - Vz0Rcp) * (x - SxLeft) / (SxRight - SxLeft); 
		//TexU = Tu0 + (Tu1 - Tu0) * (x - SxLeft) / (SxRight - SxLeft); 

		int y0 = FTrunci(FCeil(YTop));
		int y1 = FTrunci(FCeil(YBottom));

		R_DrawVerticalSpan(0, VP_HEIGHT, iTexture, 256, x, y0, y1, FFrac(TexU / ZRcp), 0, TexVBottom);

		ZRcp += ZRcpGrad;
		TexU += TexUGrad;
		YTop += YTopGrad;
		YBottom += YBottomGrad;
	}
}

void R_RenderPlanes(RenderContext_t& RenderContext)
{
	// Render floor and ceiling as horizontal spans with constant Z

	int HorizonY = (VP_HEIGHT>>1) + RenderContext.m_Shearing;

	fix32 SinAngle = DSin(RenderContext.m_Angle);
	fix32 CosAngle = DCos(RenderContext.m_Angle);

	FRandom Rnd;
	Rnd.Seed(0);

	for (int i = RenderContext.m_Planes.GetSize(); i--;)
	{
		const RasterPlane_t* pPlane = RenderContext.m_Planes[i];

		int TexWidth = g_Textures[pPlane->m_iTexture].m_Width;
		int TexHeight = g_Textures[pPlane->m_iTexture].m_Height;
		uint32* pTexData = g_Textures[1].m_pData;

		int x0 = pPlane->m_XMin;
		int x1 = pPlane->m_XMax;

		uint32 Color = Rnd.RandomInt32();

		for (int x = x0; x <= x1; x++)
		{
			int y0 = pPlane->m_YMin[x];
			int y1 = pPlane->m_YMax[x];

			if (y0 >= y1 || y0 <= HorizonY && y1 >= HorizonY)
				continue;

			fix32 Height = RenderContext.m_Pos.z - pPlane->m_Height;

			for (int y = y0; y < y1; y++)
			{
				fix32 vx = Height * WALLSCALE / (y - HorizonY);
				fix32 vy = vx * fix32(2*x - VP_WIDTH) * FOVSCALE >> 8;

				fix32 wx = CosAngle*vx - vy*SinAngle + RenderContext.m_Pos.y;
				fix32 wy = CosAngle*vy + vx*SinAngle + RenderContext.m_Pos.x;

				int u = FTrunci(TexWidth * FFrac(wx));
				int v = FTrunci(TexHeight * FFrac(wy));

				uint32 Texel = pTexData[v*TexWidth + u];

				g_Display.SetPixel(x, y, Texel);
			}
		}
	}

}

void R_RenderWorld(RenderContext_t& RenderContext)
{
	//fix32 f = 1 / DTan(ANGLE_90 / 2);
	//fvec3 v(0.99f, 0, 1);

	//fix32 px = v.x * f / v.z; 
	//fix32 py = v.y * f / v.z;

	//int sx = FTrunci( (px + 1) * (VP_WIDTH/2) );
	//int sy = FTrunci( (py + 1) * (VP_HEIGHT/2) );

	//g_Display.SetPixelSafe(sx, sy, 0xffffffff);

	ViewTransform_t ViewTransform;
	ViewTransform.m_Position.x = RenderContext.m_Pos.x;
	ViewTransform.m_Position.y = RenderContext.m_Pos.y;
	ViewTransform.m_Angle = RenderContext.m_Angle;
	ViewTransform.Precalc();

	const int nEdges = 6;
	Edge_t Edges[nEdges];

	for (int i = 0; i < nEdges; i++)
	{
		fp32 a0 = F_FP32_PI2 * i / nEdges;
		fp32 a1 = F_FP32_PI2 * (i+1) / nEdges;
		fp32 s0 = FSin(a0);
		fp32 s1 = FSin(a1);
		fp32 c0 = FCos(a0);
		fp32 c1 = FCos(a1);
		Edges[i].m_Vertices[1] = 4*fvec2(c0, s0);
		Edges[i].m_Vertices[0] = 4*fvec2(c1, s1);
		Edges[i].m_iLowerTexture = i % 6;
		Edges[i].Precalc();
	}

	for (int i = 0; i < nEdges; i++)
	{
		R_RenderWall(RenderContext, ViewTransform, Edges[i], 1.0f, -0.5f);
	}

	R_RenderPlanes(RenderContext);
}

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <windows.h>
bool IsKeyDown(int Key)
{
	return (GetAsyncKeyState(Key) & 0x8000) != 0;
}

void Test()
{
	fp32 fp = -4.45f;
	fix32 fx = fp;

	fp32 ceil_fp = FCeil(fp);
	fp32 floor_fp = FFloor(fp);
	fp32 round_fp = FRound(fp);

	fix32 ceil_fx = FCeil(fx);
	fix32 floor_fx = FFloor(fx);
	fix32 round_fx = FRound(fx);

	int trunci_fp2 = (int)fp;
	int trunci_fp = FTrunci(fp);
	int trunci_fx = FTrunci(fx);
	int roundi_fp = FRoundi(fp);
	int roundi_fx = FRoundi(fx);

	__asm nop;
}

int main()
{
	g_Display.Open(VP_WIDTH, VP_HEIGHT);

	g_Textures[0].Load("redbrick.png");
	g_Textures[1].Load("eagle.png");
	g_Textures[2].Load("greystone.png");
	g_Textures[3].Load("colorstone.png");
	g_Textures[4].Load("bluestone.png");
	g_Textures[5].Load("wood.png");

	RenderContext_t View;

	FTimer TimerFPS;
	FTimer TimerRFPS;
	fix32 dT = 0;

	fvec3 PlayerPos = vec3(0, 0, 0.0f);
	fvec3 PlayerVel;
	fix32 PlayerAngle = 0;
	fix32 PlayerAngleVel = 0;
	fix32 PlayerShearing = 0;

	const fix32 WalkSpeed(0.35f);
	const fix32 WalkDamping(15.0f);
	const fix32 LookSpeed(0.15f);
	const fix32 LookDamping(20.0f);

	do
	{
		TimerRFPS.Start();

		// Input
		{
			FStepInfo StepInfo;
			NInputKit::Update(StepInfo);

			fix32 WantedShearing = 0;

			PlayerVel -= WalkDamping*dT*PlayerVel;
			PlayerAngleVel -= LookDamping*dT*PlayerAngleVel;

			int PlayerAngleInt = FTrunci(PlayerAngle);

			if (IsKeyDown('W'))
				PlayerVel += WalkSpeed * fvec3(DSin(PlayerAngleInt), DCos(PlayerAngleInt), 0);
			if (IsKeyDown('S'))
				PlayerVel -= WalkSpeed * fvec3(DSin(PlayerAngleInt), DCos(PlayerAngleInt), 0);
			if (IsKeyDown('Q'))
				PlayerVel -= WalkSpeed * fvec3(DSin(PlayerAngleInt+ANGLE_90), DCos(PlayerAngleInt+ANGLE_90), 0);
			if (IsKeyDown('E'))
				PlayerVel += WalkSpeed * fvec3(DSin(PlayerAngleInt+ANGLE_90), DCos(PlayerAngleInt+ANGLE_90), 0);
			if (IsKeyDown('R'))
				PlayerVel.z += fix32(0.25f);
			if (IsKeyDown('F'))
				PlayerVel.z -= fix32(0.25f);
			if (IsKeyDown('A'))
				PlayerAngleVel -= LookSpeed * ANGLE_90;
			if (IsKeyDown('D'))
				PlayerAngleVel += LookSpeed * ANGLE_90;
			if (IsKeyDown('T'))
				WantedShearing += 200;
			if (IsKeyDown('G'))
				WantedShearing -= 200;

			if (PlayerShearing != WantedShearing)
				PlayerShearing = FLerp(PlayerShearing, WantedShearing, 5*dT);

			if (PlayerVel.x != 0 || PlayerVel.y != 0 || PlayerVel.z != 0)
			{
				fvec3 NewPos = PlayerPos + dT * PlayerVel;
				//int iBlock = g_pMapData[FTrunci(NewPos.y)*16 + FTrunci(NewPos.x)];
				//if (iBlock >= 0)
				//{
				//	fix32 HeightDiff = g_pBlocks[iBlock].m_FloorHeight - (PlayerPos.z - fix32(0.5f));
				//	if (HeightDiff < fix32(0.4f))
				//		PlayerPos = NewPos;
				//}
				//else
					PlayerPos = NewPos;
			}

			if (PlayerAngleVel != 0)
				PlayerAngle += dT * PlayerAngleVel;
		}

		{
			//int iBlock = g_pMapData[FTrunci(PlayerPos.y)*16 + FTrunci(PlayerPos.x)];
			//fix32 NewZ = fix32(0.5f);

			//if (iBlock >= 0 && g_pBlocks[iBlock].m_FloorHeight < g_pBlocks[iBlock].m_CeilingHeight)
			//	NewZ = g_pBlocks[iBlock].m_FloorHeight + fix32(0.5f);

			//PlayerPos.z = FLerp(PlayerPos.z, NewZ, 10*dT);
			//PlayerPos.z += 0.1f*FSin(2*FGetTime32());
		}

		// Debug render
#if 0
		{
			uint32 Color;

			for (int y = 0; y < 16; y++)
			{
				for (int x = 0; x < 16; x++)
				{
					const Block_t& Block = g_pBlocks[g_pMapData[y*16+x]];

					int Height = (64 * (Block.m_CeilingHeight - Block.m_FloorHeight)).GetTruncInt();
					Height = FClamp(Height, 0, 255);

					Color = 0xff000000 | Height | (Height << 8) | (Height << 16);
					
					Canvas.Rect(16*x+1, 16*y+1, 16*x+15, 16*y+15, Color);
				}
			}

			int vx = (16*PlayerPos.x).GetTruncInt();
			int vy = (16*PlayerPos.y).GetTruncInt();
			Canvas.Rect(vx, vy, vx+1,vy+1, 0xffff0000);
		}
#endif

		g_Display.Clear();

		// Render view
		{
			TimerFPS.Start();
			View.InitFrame();
			View.m_Pos = PlayerPos;
			View.m_Angle = FTrunci(PlayerAngle);
			View.m_Shearing = FTrunci(PlayerShearing);

			R_RenderWorld(View);

			TimerFPS.Stop();
		}

		g_Display.PageFlip();

#ifdef F_ENABLE_PROFILER
		FProfiler::Reset();
#endif
		//FThread_Sleep(0.001f);

		dT = fix32(TimerRFPS.Reset());

		{
			fp32 t = TimerFPS.Reset();
			FTraceMsg("SPF: %.1f ms, FPS: %.0f\n", t*1000, 1.0f/t);
		}
	}
	while (!IsKeyDown('P'));

	return 0;
}
