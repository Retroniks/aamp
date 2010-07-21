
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

const int VP_WIDTH		= 500;
const int VP_HEIGHT		= 500;
//const int VP_VFOV		= ANGLE_90;
//const int VP_HFOV		= VP_VFOV * VP_WIDTH / VP_HEIGHT;
const fp32 VP_ASPECT	= fp32(VP_WIDTH) / fp32(VP_HEIGHT);

const int WALLSCALE		= VP_HEIGHT;// * VP_VFOV/VP_HFOV;
//const fp32	FOVSCALE	= 256 * DTan(VP_HFOV/2) / VP_WIDTH; // Scale by 256 for better precision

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
	fp32 m_Height;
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
	vec3 m_Position;
	fp32 m_AngleSin;
	fp32 m_AngleCos;
	fp32 m_Angle;

	void Precalc()
	{
		m_AngleSin = FSin(m_Angle);
		m_AngleCos = FCos(m_Angle);
	}

	vec2 Transform(const vec2& WorldPos) const
	{
		fp32 x = WorldPos.x - m_Position.x;
		fp32 y = WorldPos.y - m_Position.y;

		return vec2(
			m_AngleCos*x - y*m_AngleSin,
			m_AngleCos*y + x*m_AngleSin);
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

	void AddPlaneSpan(int iColumn, int y0, int y1, int iTexture, fp32 Height)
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

	vec3 m_Pos;
	fp32 m_Angle;
	int32 m_Shearing;
};

Texture_t g_Textures[8];
Display_t g_Display;

void R_DrawVerticalSpan(int ClipUpper, int ClipLower, int iTexture, int Shade, int x, int y0, int y1, fp32 u, fp32 v0, fp32 v1)
{
	if (y0 >= y1 || y0 >= ClipLower || y1 <= ClipUpper)
		return;

	const int FixBits = 24;
	const int FixOne = 1 << FixBits;

	int TexWidth = g_Textures[iTexture].m_Width;
	int TexHeight = g_Textures[iTexture].m_Height;

	int TexV = FTrunci(FixOne * v0 * TexHeight);
	int TexVGrad = FTrunci(FixOne * TexHeight * (v1 - v0) / (y1 - y0));

	if (y0 < ClipUpper)
	{
		TexV = (ClipUpper - y0) * TexVGrad; 
		y0 = ClipUpper;
	}
	if (y1 > ClipLower)
		y1 = ClipLower;

	int RepeatBitmask = TexHeight-1;
	int Stride = VP_WIDTH*4;

	uint8* F_RESTRICT pScreen = (uint8*)(g_Display.GetBuffer() + y0*VP_WIDTH + x);
	uint32* F_RESTRICT pTexels = g_Textures[iTexture].m_pData + TexWidth*FTrunci(TexWidth * u);

	register uint32 Texel;

	for (int i = y1 - y0; i--;)
	{
		Texel = pTexels[(TexV>>FixBits)&RepeatBitmask];

		//pScreen[0] = (Texel & 0xFF) * ModColor >> 8;
		//pScreen[1] = ((Texel >> 8) & 0xFF) * ModColor >> 8;
		//pScreen[2] = ((Texel >> 16) & 0xFF) * ModColor >> 8;
		*(uint32*)pScreen = Texel;
		pScreen += Stride;
		TexV += TexVGrad;
	}
}

//void R_DrawFlat(int iTexture, int Shade, int x, int y0, int y1, fp32 u0, fp32 u1, fp32 v0, fp32 v1)
//{
//	if (y0 >= y1)
//		return;
//
//	int TexWidth = g_Textures[iTexture].m_Width;
//	int TexHeight = g_Textures[iTexture].m_Height;
//
//	int TexU = FIX32_ONE.n * u0 * TexWidth;
//	int TexV = v0 * TexHeight;
//	int TexUGrad = (TexWidth * (u1.n - u0.n)) / (y1 - y0);
//	int TexVGrad = (TexHeight * (v1.n - v0.n)) / (y1 - y0);
//
//	int RepeatBitmask = TexHeight-1;
//	int Stride = VP_WIDTH*4;
//
//	uint8* pScreen = (uint8*)(g_Display.GetBuffer() + y0*VP_WIDTH + x);
//	uint32* pTexels = g_Textures[iTexture].m_pData;
//
//	for (int i = y1 - y0; i--;)
//	{
//		register uint32 Color = pTexels[(TexV>>fp32_FRACBITS)*TexWidth + (TexU>>fp32_FRACBITS)];
//
//		*(uint32*)pScreen = Color;
//
//		pScreen += Stride;
//		TexU += TexUGrad;
//		TexV += TexVGrad;
//	}
//}

void R_RenderWall(RenderContext_t& RenderContext, const ViewTransform_t& ViewTransform, const Edge_t& Edge, fp32 WyTop, fp32 WyBottom)
{
	const fp32 ZMin = 0.1f;

	// Edge vertices in view-space
	vec2 Vp0 = ViewTransform.Transform(Edge.m_Vertices[0]);
	vec2 Vp1 = ViewTransform.Transform(Edge.m_Vertices[1]);

	WyTop -= ViewTransform.m_Position.z;
	WyBottom -= ViewTransform.m_Position.z;

	// Ignore edge if completely behind clipping plane
	if (Vp0.y < ZMin && Vp1.y < ZMin)
		return;

	// Texture coordinate
	fp32 Tu0 = Edge.m_TexU[0];
	fp32 Tu1 = Edge.m_TexU[1];

	// Perform Z-clipping
	if (Vp0.y < ZMin)
	{
		vec2 d = Vp1 - Vp0;

		Tu0 = Tu0 + (Tu1 - Tu0) * (ZMin - Vp0.y) / (Vp1.y - Vp0.y);
		Vp0.x += (ZMin - Vp0.y) * d.x / d.y;
		Vp0.y = ZMin;
	}
	else if (Vp1.y < ZMin)
	{
		vec2 d = Vp1 - Vp0;

		Tu1 = Tu1 - (Tu1 - Tu0) * (ZMin - Vp1.y) / (Vp0.y - Vp1.y);
		Vp1.x += (ZMin - Vp1.y) * d.x / d.y;
		Vp1.y = ZMin;
	}

	// Project left and right sides
	fp32 Vz0Rcp = 1 / Vp0.y;
	fp32 Vz1Rcp = 1 / Vp1.y;
	fp32 PxLeft = Vp0.x * Vz0Rcp + 1;
	fp32 PxRight = Vp1.x * Vz1Rcp + 1;

	if (PxRight <= PxLeft || PxRight <= 0 || PxLeft >= 2)
		return;

	// Scale to screen
	PxLeft *= VP_WIDTH/2;
	PxRight *= VP_WIDTH/2;

	// Must cover at least one pixel
	if (PxRight - PxLeft < 1)
		return;

	// Project top and bottom sides
	fp32 PyTopLeft = 1 - WyTop * Vz0Rcp;
	fp32 PyBottomLeft = 1 - WyBottom * Vz0Rcp;
	fp32 PyTopRight = 1 - WyTop * Vz1Rcp;
	fp32 PyBottomRight = 1 - WyBottom * Vz1Rcp;

	PyTopLeft *= VP_HEIGHT/2;
	PyTopRight *= VP_HEIGHT/2;
	PyBottomLeft *= VP_HEIGHT/2;
	PyBottomRight *= VP_HEIGHT/2;

	Tu0 *= Vz0Rcp;
	Tu1 *= Vz1Rcp;

	fp32 WidthRcp = 1 / fp32(PxRight - PxLeft);
	fp32 TexVBottom = WyTop - WyBottom;

	fp32 YTop = PyTopLeft;
	fp32 YBottom = PyBottomLeft;
	fp32 YTopGrad = (PyTopRight - PyTopLeft) * WidthRcp;
	fp32 YBottomGrad = (PyBottomRight - PyBottomLeft) * WidthRcp;

	fp32 ZRcp = Vz0Rcp;
	fp32 ZRcpGrad = (Vz1Rcp - Vz0Rcp) * WidthRcp;

	fp32 TexU = Tu0;
	fp32 TexUGrad = (Tu1 - Tu0) * WidthRcp;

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
		int y0 = FTrunci(FCeil(YTop));
		int y1 = FTrunci(FCeil(YBottom));

		R_DrawVerticalSpan(0, VP_HEIGHT, iTexture, 256, x, y0, y1, FFrac(TexU / ZRcp), 0, TexVBottom);

		ZRcp += ZRcpGrad;
		TexU += TexUGrad;
		YTop += YTopGrad;
		YBottom += YBottomGrad;

		RenderContext.AddPlaneSpan(x, 0, y0, 3, WyTop);
		RenderContext.AddPlaneSpan(x, y1, VP_HEIGHT, 4, WyBottom);
	}
}

void R_RenderPlanes(RenderContext_t& RenderContext)
{
	// Render floor and ceiling as horizontal spans with constant Z

	int Shearing = RenderContext.m_Shearing;

	fp32 SinAngle = FSin(RenderContext.m_Angle);
	fp32 CosAngle = FCos(RenderContext.m_Angle);

	FRandom Rnd;
	Rnd.Seed(0);

	for (int i = RenderContext.m_Planes.GetSize(); i--;)
	{
		const RasterPlane_t* pPlane = RenderContext.m_Planes[i];

		int TexWidth = g_Textures[pPlane->m_iTexture].m_Width;
		int TexHeight = g_Textures[pPlane->m_iTexture].m_Height;
		uint32* F_RESTRICT pTexData = g_Textures[pPlane->m_iTexture].m_pData;

		int x0 = pPlane->m_XMin;
		int x1 = pPlane->m_XMax;

		uint32 Color = Rnd.RandomInt32();

		for (int x = x0; x <= x1; x++)
		{
			int y0 = pPlane->m_YMin[x];
			int y1 = pPlane->m_YMax[x];

			if (y0 >= y1)
				continue;

			fp32 Height = pPlane->m_Height;

			for (int y = y0; y < y1; y++)
			{
				fp32 Vx = Height * VP_HEIGHT / (2*(y + Shearing) - VP_HEIGHT);
				fp32 Vz = Vx * fp32(2*x - VP_WIDTH) * (1.0f / VP_WIDTH);

				fp32 Wx = CosAngle*Vx - Vz*SinAngle - RenderContext.m_Pos.y;
				fp32 Wz = CosAngle*Vz + Vx*SinAngle - RenderContext.m_Pos.x;

				int Tu = FTrunci(TexWidth * Wx) & (TexWidth-1);
				int Tv = FTrunci(TexHeight * Wz) & (TexHeight-1);

				uint32 Texel = pTexData[Tv*TexWidth + Tu];

				g_Display.SetPixel(x, y, Texel);
			}
		}
	}

}

void R_RenderWorld(RenderContext_t& RenderContext)
{
	//fp32 f = 1 / DTan(ANGLE_90 / 2);
	//vec3 Tv(0.99f, 0, 1);

	//fp32 px = Tv.x * f / Tv.z; 
	//fp32 py = Tv.y * f / Tv.z;

	//int sx = FTrunci( (px + 1) * (VP_WIDTH/2) );
	//int sy = FTrunci( (py + 1) * (VP_HEIGHT/2) );

	//g_Display.SetPixelSafe(sx, sy, 0xffffffff);

	ViewTransform_t ViewTransform;
	ViewTransform.m_Position = RenderContext.m_Pos;
	ViewTransform.m_Angle = RenderContext.m_Angle;
	ViewTransform.Precalc();

	const int nEdges = 8;
	Edge_t Edges[nEdges];

	for (int i = 0; i < nEdges; i++)
	{
		fp32 a0 = F_FP32_PI2 * i / nEdges;
		fp32 a1 = F_FP32_PI2 * (i+1) / nEdges;
		fp32 s0 = FSin(a0);
		fp32 s1 = FSin(a1);
		fp32 c0 = FCos(a0);
		fp32 c1 = FCos(a1);
		Edges[i].m_Vertices[1] = 4*vec2(c0, s0);
		Edges[i].m_Vertices[0] = 4*vec2(c1, s1);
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
	fp32 fx = fp;

	fp32 ceil_fp = FCeil(fp);
	fp32 floor_fp = FFloor(fp);
	fp32 round_fp = FRound(fp);

	fp32 ceil_fx = FCeil(fx);
	fp32 floor_fx = FFloor(fx);
	fp32 round_fx = FRound(fx);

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
	fp32 dT = 0;

	vec3 PlayerPos = vec3(0, 0, 0.0f);
	vec3 PlayerVel;
	fp32 PlayerAngle = 0;
	fp32 PlayerAngleVel = 0;
	fp32 PlayerShearing = 0;

	const fp32 WalkSpeed(20.0f);
	const fp32 WalkDamping(10.0f);
	const fp32 LookSpeed(20.0f);
	const fp32 LookDamping(10.0f);

	do
	{
		TimerRFPS.Start();

		// Input
		{
			FStepInfo StepInfo;
			NInputKit::Update(StepInfo);

			fp32 WantedShearing = 0;

			PlayerVel -= WalkDamping*dT*PlayerVel;
			PlayerAngleVel -= LookDamping*dT*PlayerAngleVel;

			if (IsKeyDown('W'))
				PlayerVel += dT * WalkSpeed * vec3(FSin(PlayerAngle), FCos(PlayerAngle), 0);
			if (IsKeyDown('S'))
				PlayerVel -= dT * WalkSpeed * vec3(FSin(PlayerAngle), FCos(PlayerAngle), 0);
			if (IsKeyDown('Q'))
				PlayerVel -= dT * WalkSpeed * vec3(FSin(PlayerAngle+F_FP32_PIHALF), FCos(PlayerAngle+F_FP32_PIHALF), 0);
			if (IsKeyDown('E'))
				PlayerVel += dT * WalkSpeed * vec3(FSin(PlayerAngle+F_FP32_PIHALF), FCos(PlayerAngle+F_FP32_PIHALF), 0);
			if (IsKeyDown('R'))
				PlayerVel.z += dT * 10;
			if (IsKeyDown('F'))
				PlayerVel.z -= dT * 10;
			if (IsKeyDown('A'))
				PlayerAngleVel -= dT * LookSpeed * F_FP32_PIHALF;
			if (IsKeyDown('D'))
				PlayerAngleVel += dT * LookSpeed * F_FP32_PIHALF;
			if (IsKeyDown('T'))
				WantedShearing += dT * 200;
			if (IsKeyDown('G'))
				WantedShearing -= dT * 200;

			if (PlayerShearing != WantedShearing)
				PlayerShearing = FLerp(PlayerShearing, WantedShearing, 5*dT);

			if (PlayerVel.x != 0 || PlayerVel.y != 0 || PlayerVel.z != 0)
			{
				vec3 NewPos = PlayerPos + dT * PlayerVel;
				//int iBlock = g_pMapData[FTrunci(NewPos.y)*16 + FTrunci(NewPos.x)];
				//if (iBlock >= 0)
				//{
				//	fp32 HeightDiff = g_pBlocks[iBlock].m_FloorHeight - (PlayerPos.z - fp32(0.5f));
				//	if (HeightDiff < fp32(0.4f))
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
			//fp32 NewZ = fp32(0.5f);

			//if (iBlock >= 0 && g_pBlocks[iBlock].m_FloorHeight < g_pBlocks[iBlock].m_CeilingHeight)
			//	NewZ = g_pBlocks[iBlock].m_FloorHeight + fp32(0.5f);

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

		//g_Display.Clear();

		// Render view
		{
			TimerFPS.Start();
			View.InitFrame();
			View.m_Pos = PlayerPos;
			View.m_Angle = PlayerAngle;
			View.m_Shearing = FTrunci(PlayerShearing);

			R_RenderWorld(View);

			TimerFPS.Stop();
		}

		g_Display.PageFlip();

#ifdef F_ENABLE_PROFILER
		FProfiler::Reset();
#endif
		//FThread_Sleep(0.001f);

		dT = fp32(TimerRFPS.Reset());

		{
			fp32 t = TimerFPS.Reset();
			FTraceMsg("SPF: %.1f ms, FPS: %.0f\n", t*1000, 1.0f/t);
		}
	}
	while (!IsKeyDown('P'));

	return 0;
}
