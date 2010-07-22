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

const int VP_WIDTH		= 800;
const int VP_HEIGHT		= 450;
const fp32 VP_VFOV		= F_FP32_PI/3;
const fp32 VP_HFOV		= VP_VFOV * VP_WIDTH / VP_HEIGHT;
const fp32 PROJ_FH		= FCot(VP_VFOV/2) * VP_HEIGHT / VP_WIDTH;
const fp32 PROJ_FV		= FCot(VP_VFOV/2);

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
			m_WidthBit = FLog2((uint32)m_Width);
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
	int16 m_WidthBit;
	int16 m_Height;
	uint32* m_pData;
};

struct RasterPlane_t
{
	fp32 m_Height;
	int16 m_iTexture;
	int16 m_XMin;					// inclusive
	int16 m_XMax;					// exclusive
	int16 m_YMin;					// inclusive
	int16 m_YMax;					// exclusive
	int16 m_ColumnYMin[VP_WIDTH];	// inclusive
	int16 m_ColumnYMax[VP_WIDTH];	// exclisive

	RasterPlane_t()
	{
		m_XMin = VP_WIDTH+1;
		m_XMax = -1;
		m_YMin = VP_HEIGHT+1;
		m_YMax = -1;

		for (int i = 0; i < VP_WIDTH; i++)
		{
			m_ColumnYMin[i] = VP_HEIGHT+1;
			m_ColumnYMax[i] = -1;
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
	RenderContext_t() : m_Heap(F_KILOBYTES(128))
	{
		m_Angle = 0;
		m_Shearing = 0;
	}

	void InitFrame()
	{
		m_Heap.Rewind();
		m_Planes.Clear();
	}

	void AddPlaneSpan(int x, int y0, int y1, int iTexture, fp32 Height)
	{
		F_ASSERT(x >= 0 && x < VP_WIDTH && y0 < y1 && y0 >= 0 && y1 <= VP_HEIGHT);

		RasterPlane_t* pPlane = 0x0;

		//for (int i = m_Planes.GetSize(); i--;)
		for (int i = 0; i < m_Planes.GetSize(); i++)
		{
			RasterPlane_t* pPlane2 = m_Planes[i];
			if (pPlane2->m_Height == Height &&
				pPlane2->m_iTexture == iTexture &&
				(pPlane2->m_ColumnYMax[x] < pPlane2->m_ColumnYMin[x] || 
				pPlane2->m_ColumnYMax[x] == y0 ||
				pPlane2->m_ColumnYMin[x] == y1))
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

		pPlane->m_ColumnYMin[x] = FMin(pPlane->m_ColumnYMin[x], y0);
		pPlane->m_ColumnYMax[x] = FMax(pPlane->m_ColumnYMax[x], y1);
		pPlane->m_XMin = FMin(pPlane->m_XMin, x);
		pPlane->m_XMax = FMax(pPlane->m_XMax, x+1);
		pPlane->m_YMin = FMin(pPlane->m_YMin, y0);
		pPlane->m_YMax = FMax(pPlane->m_YMax, y1);
	}

	FMemHeap_Incremental m_Heap;
	FArrayPOD<RasterPlane_t*> m_Planes;

	vec3 m_Pos;
	fp32 m_Angle;
	fp32 m_Shearing;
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

	int TexV = int(FixOne * v0 * TexHeight);
	int TexVGrad = int(FixOne * TexHeight * (v1 - v0) / (y1 - y0));

	if (y0 < ClipUpper)
	{
		TexV = (ClipUpper - y0) * TexVGrad; 
		y0 = ClipUpper;
	}
	if (y1 > ClipLower)
		y1 = ClipLower;

	int Stride = VP_WIDTH*4;
	int WidthRepeatBitmask = TexWidth-1;
	int HeightRepeatBitmask = TexHeight-1;

	uint8* F_RESTRICT pScreen = (uint8*)(g_Display.GetBuffer() + y0*VP_WIDTH + x);
	uint32* F_RESTRICT pTexels = g_Textures[iTexture].m_pData + TexWidth*(int(TexWidth * u) & WidthRepeatBitmask);

	register uint32 Texel;

	for (int i = y1 - y0; i--;)
	{
		Texel = pTexels[(TexV>>FixBits)&HeightRepeatBitmask];

		//pScreen[0] = (Texel & 0xFF) * ModColor >> 8;
		//pScreen[1] = ((Texel >> 8) & 0xFF) * ModColor >> 8;
		//pScreen[2] = ((Texel >> 16) & 0xFF) * ModColor >> 8;
		*(uint32*)pScreen = Texel;
		pScreen += Stride;
		TexV += TexVGrad;
	}
}

//void R_DrawFlat(int iTexture, int Shade, int Sx, int SyTop, int SyBottom, fp32 u0, fp32 u1, fp32 v0, fp32 v1)
//{
//	if (SyTop >= SyBottom)
//		return;
//
//	int TexWidth = g_Textures[iTexture].m_Width;
//	int TexHeight = g_Textures[iTexture].m_Height;
//
//	int TexU = FIX32_ONE.n * u0 * TexWidth;
//	int TexV = v0 * TexHeight;
//	int TexUGrad = (TexWidth * (u1.n - u0.n)) / (SyBottom - SyTop);
//	int TexVGrad = (TexHeight * (v1.n - v0.n)) / (SyBottom - SyTop);
//
//	int HeightRepeatBitmask = TexHeight-1;
//	int Stride = VP_WIDTH*4;
//
//	uint8* pScreen = (uint8*)(g_Display.GetBuffer() + SyTop*VP_WIDTH + Sx);
//	uint32* pTexels = g_Textures[iTexture].m_pData;
//
//	for (int i = SyBottom - SyTop; i--;)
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
	// Convensions:
	//	Wx = World-space coordinate
	//	Vz = View-space	coordinate
	//	Px = Projected coordinate
	//	Sx = Screen-space coordinate (integral pixel value)
	//  Tx = Texture coordinate

	const fp32 VzClip = 0.1f;

	// Edge vertices in view-space
	vec2 Vp0 = ViewTransform.Transform(Edge.m_Vertices[0]);
	vec2 Vp1 = ViewTransform.Transform(Edge.m_Vertices[1]);

	// Ignore edge if completely behind clipping plane
	if (Vp0.y < VzClip && Vp1.y < VzClip)
		return;

	// Texture coordinate
	fp32 Tu0 = Edge.m_TexU[0];
	fp32 Tu1 = Edge.m_TexU[1];

	// Perform Z-clipping if necessary
	if (Vp0.y < VzClip)
	{
		vec2 d = Vp1 - Vp0;

		// Interpolate texture coordinate
		Tu0 = Tu0 + (Tu1 - Tu0) * (VzClip - Vp0.y) / (Vp1.y - Vp0.y);

		// Vp0 now lies on the clipping plane
		Vp0.x += (VzClip - Vp0.y) * d.x / d.y;
		Vp0.y = VzClip;
	}
	else if (Vp1.y < VzClip)
	{
		vec2 d = Vp1 - Vp0;

		// Interpolate texture coordinate
		Tu1 = Tu1 - (Tu1 - Tu0) * (VzClip - Vp1.y) / (Vp0.y - Vp1.y);
		
		// Vp0 now lies on the clipping plane
		Vp1.x += (VzClip - Vp1.y) * d.x / d.y;
		Vp1.y = VzClip;
	}

	// Compute Z reciprocals
	fp32 Vz0Rcp = 1 / Vp0.y;
	fp32 Vz1Rcp = 1 / Vp1.y;

	// Project left and right sides
	fp32 PxLeft = PROJ_FH * Vp0.x * Vz0Rcp + 1;
	fp32 PxRight = PROJ_FH * Vp1.x * Vz1Rcp + 1;

	// Ignore if outside screen
	if (PxRight <= PxLeft || PxRight <= 0 || PxLeft >= 2)
		return;

	// Scale to screen coordinates
	PxLeft *= VP_WIDTH/2;
	PxRight *= VP_WIDTH/2;

	// Must cover at least one slice of pixels
	if (PxRight - PxLeft < 1)
		return;

	// Project top and bottom sides
	WyTop -= ViewTransform.m_Position.z;
	WyBottom -= ViewTransform.m_Position.z;

	fp32 PyTopLeft = 1 - PROJ_FV * WyTop * Vz0Rcp;
	fp32 PyTopRight = 1 - PROJ_FV * WyTop * Vz1Rcp;
	fp32 PyBottomLeft = 1 - PROJ_FV * WyBottom * Vz0Rcp;
	fp32 PyBottomRight = 1 - PROJ_FV * WyBottom * Vz1Rcp;

	// Ignore if outside screen
	if (PyTopLeft >= PyBottomLeft || PyTopLeft >= 2 && PyTopRight >= 2 || PyBottomLeft <= 0 && PyBottomRight <= 0)
		return;

	// Scale to screen coordinates
	PyTopLeft *= VP_HEIGHT/2;
	PyTopRight *= VP_HEIGHT/2;
	PyBottomLeft *= VP_HEIGHT/2;
	PyBottomRight *= VP_HEIGHT/2;

	// Apply fake look up/down
	fp32 Shearing = RenderContext.m_Shearing;
	PyTopLeft -= Shearing;
	PyTopRight -= Shearing;
	PyBottomLeft -= Shearing;
	PyBottomRight -= Shearing;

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

	// Clip to left and right side of screen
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

	int SxLeft = int(PxLeft);
	int SxRight = int(PxRight);
	int iTexture = Edge.m_iLowerTexture;

	for (int Sx = SxLeft; Sx < SxRight; Sx++)
	{
		int SyTop = int(FCeil(YTop));
		int SyBottom = int(FCeil(YBottom));

		R_DrawVerticalSpan(0, VP_HEIGHT, iTexture, 256, Sx, SyTop, SyBottom, TexU / ZRcp, 0, TexVBottom);

		ZRcp += ZRcpGrad;
		TexU += TexUGrad;
		YTop += YTopGrad;
		YBottom += YBottomGrad;

		if (SyTop-1 > 0)
			RenderContext.AddPlaneSpan(Sx, 0, SyTop, 3, WyTop);
		if (SyBottom < VP_HEIGHT-1)
			RenderContext.AddPlaneSpan(Sx, SyBottom, VP_HEIGHT, 4, WyBottom);
	}
}

void R_RenderPlanes(RenderContext_t& RenderContext)
{
	// Render floor and ceiling as horizontal spans with constant Z

	fp32 Shearing = RenderContext.m_Shearing;

	fp32 SinAngle = FSin(RenderContext.m_Angle);
	fp32 CosAngle = FCos(RenderContext.m_Angle);

	FRandom Rnd;
	Rnd.Seed(0);

	for (int i = RenderContext.m_Planes.GetSize(); i--;)
	{
		const RasterPlane_t* pPlane = RenderContext.m_Planes[i];

		int TexWidth = g_Textures[pPlane->m_iTexture].m_Width;
		int TexWidthBit = g_Textures[pPlane->m_iTexture].m_WidthBit;
		int TexHeight = g_Textures[pPlane->m_iTexture].m_Height;
		uint32* F_RESTRICT pTexData = g_Textures[pPlane->m_iTexture].m_pData;

		int SxMin = pPlane->m_XMin;
		int SxMax = pPlane->m_XMax;
		int SyMin = pPlane->m_YMin;
		int SyMax = pPlane->m_YMax;

		uint32 Color = Rnd.RandomInt32();
		fp32 Height = pPlane->m_Height;

#if 0
		for (int Sx = SxMin; Sx < SxMax; Sx++)
		{
			int SyColumnMin = pPlane->m_YColumnMin[Sx];
			int SyColumnMax = pPlane->m_YColumnMax[Sx];

			if (SyColumnMax <= SyColumnMin)
				continue;

			fp32 CoeffX = fp32(2*Sx - VP_WIDTH) * (1.0f / (VP_WIDTH*PROJ_FH));

			for (int Sy = SyColumnMin; Sy < SyColumnMax; Sy++)
			{
				fp32 Vx = Height * (VP_HEIGHT*PROJ_FV) / (2*(Sy + Shearing) - VP_HEIGHT);
				fp32 Vz = Vx * CoeffX;

				fp32 Wx = CosAngle*Vx - Vz*SinAngle - RenderContext.m_Pos.y;
				fp32 Wz = CosAngle*Vz + Vx*SinAngle - RenderContext.m_Pos.x;

				int Tu = int(TexWidth * Wx) & (TexWidth-1);
				int Tv = int(TexHeight * Wz) & (TexHeight-1);

				uint32 Texel = pTexData[Tv*TexWidth + Tu];

				g_Display.SetPixel(Sx, Sy, Texel);
			}
		}
#else
		uint32* F_RESTRICT pScreen = (g_Display.GetBuffer() + SyMin*VP_WIDTH + SxMin);
		int Stride = VP_WIDTH + SxMin - SxMax;

		fp32 ProjXMin = fp32(SxMin*2 - VP_WIDTH) * (1.0f / (VP_WIDTH*PROJ_FH));
		fp32 ProjXMax = fp32(SxMax*2 - VP_WIDTH) * (1.0f / (VP_WIDTH*PROJ_FH));
		fp32 WidthRcp = 1.0f / (SxMax - SxMin);

		int TvShift = 16 - TexWidthBit;
		int TvMask = (TexHeight-1) << TexWidthBit;
		int TuMask = TexWidth-1;

		for (int Sy = SyMin; Sy < SyMax; Sy++)
		{
			fp32 Vz = Height * (VP_HEIGHT*PROJ_FV) / ((Sy + Shearing)*2 - VP_HEIGHT);
			fp32 VxMin = Vz * ProjXMin;
			fp32 VxMax = Vz * ProjXMax;
			fp32 VzGrad = (VxMax - VxMin) * WidthRcp;

			fp32 Wx = CosAngle*Vz - VxMin*SinAngle - RenderContext.m_Pos.y;
			fp32 Wz = CosAngle*VxMin + Vz*SinAngle - RenderContext.m_Pos.x;
			fp32 WxGrad = -VzGrad*SinAngle;
			fp32 WzGrad = VzGrad*CosAngle;

			int Tu = int(0x10000 * TexWidth * Wx);
			int Tv = int(0x10000 * TexHeight * Wz);
			int TuGrad = int(0x10000 * TexWidth * WxGrad);
			int TvGrad = int(0x10000 * TexHeight * WzGrad);

			for (int Sx = SxMin; Sx < SxMax; Sx++)
			{
				int SyMin = pPlane->m_ColumnYMin[Sx];
				int SyMax = pPlane->m_ColumnYMax[Sx];

				if (Sy >= SyMin && Sy < SyMax)
				{
					*pScreen = pTexData[((Tv>>TvShift)&TvMask) + ((Tu>>16)&TuMask)];
				}

				Tu += TuGrad;
				Tv += TvGrad;
				pScreen++;
			}

			pScreen += Stride;
		}
#endif
	}
}

void R_RenderWorld(RenderContext_t& RenderContext)
{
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
		R_RenderWall(RenderContext, ViewTransform, Edges[i], 1.5f, -0.5f);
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
#include <cmath>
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
				WantedShearing -= 100;
			if (IsKeyDown('G'))
				WantedShearing += 100;

			if (PlayerShearing != WantedShearing)
				PlayerShearing = FLerp(PlayerShearing, WantedShearing, 5*dT);

			if (PlayerVel.x != 0 || PlayerVel.y != 0 || PlayerVel.z != 0)
			{
				vec3 NewPos = PlayerPos + dT * PlayerVel;
				//int iBlock = g_pMapData[int(NewPos.Sy)*16 + FTrunc(NewPos.Sx)];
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
			//int iBlock = g_pMapData[FTrunc(PlayerPos.Sy)*16 + FTrunc(PlayerPos.Sx)];
			//fp32 NewZ = fp32(0.5f);

			//if (iBlock >= 0 && g_pBlocks[iBlock].m_FloorHeight < g_pBlocks[iBlock].m_CeilingHeight)
			//	NewZ = g_pBlocks[iBlock].m_FloorHeight + fp32(0.5f);

			//PlayerPos.z = FLerp(PlayerPos.z, NewZ, 10*dT);
			//PlayerPos.z += 0.1f*FSin(2*FGetTime32());
		}

		//g_Display.Clear();

		// Render view
		{
			TimerFPS.Start();
			View.InitFrame();
			View.m_Pos = PlayerPos;
			View.m_Angle = PlayerAngle;
			View.m_Shearing = PlayerShearing;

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
