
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
#include "tinyptc/tinyptc.h"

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

const int WALLSCALE		= VP_WIDTH * VP_VFOV/VP_HFOV;
const fix32	FOVSCALE	= 256 * DTan(VP_HFOV/2) / VP_WIDTH; // Scale by 256 for better precision

typedef FVector2<fix32> fvec2;
typedef FVector3<fix32> fvec3;

class Canvas_t
{
public:
	Canvas_t()
	{
		m_pPixels = FNew uint32 [VP_WIDTH * VP_HEIGHT];
	}

	~Canvas_t()
	{
		FDelete [] m_pPixels;
	}

	void Clear()
	{
		FMemZero(m_pPixels, VP_WIDTH*VP_HEIGHT*4);
	}

	void Display()
	{
		ptc_update(m_pPixels);
	}

	void Rect(int x0, int y0, int x1, int y1, uint32 Color)
	{
		for (int y = y0; y < y1; y++)
			for (int x = x0; x < x1; x++)
				SetPixel(x, y, Color);
	}

	F_FORCEINLINE void SetPixel(int x, int y, uint32 Color)
	{
		m_pPixels[y*VP_WIDTH+x] = Color;
	}
	F_FORCEINLINE void SetPixelSafe(int x, int y, uint32 Color)
	{
		if (x >= 0 && x < VP_WIDTH && y >= 0 && y < VP_HEIGHT)
			m_pPixels[y*VP_WIDTH+x] = Color;
	}
	F_FORCEINLINE void SetPixelSafe(int x, int y, int r, int g, int b)
	{
		SetPixelSafe(x, y, b | (g<<8) | (r<<16));
	}

	uint32* m_pPixels;
} Canvas;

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

struct Sector_t
{
	fix32 m_FloorHeight;
	fix32 m_CeilingHeight;

	int16 m_iFloorTexture;
	int16 m_iCeilingTexture;
	int16 m_iLowerWallTexture;
	int16 m_iUpperWallTexture;

	uint16 m_LightLevel;
};

class RasterPlane_t
{
public:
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

	fix32 m_Height;
	int16 m_iTexture;
	int16 m_XMin;
	int16 m_XMax;
	int16 m_YMin[VP_WIDTH];
	int16 m_YMax[VP_WIDTH];
};

class ViewContext_t
{
public:
	ViewContext_t() : m_Heap(F_KILOBYTE(128))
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
	fix32 m_Shearing;
};

const int MapWidth = 16;
const int MapHeight = 16;
uint8 g_pMapData[] = {
	1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,
	2,5,5,5,5,5,5,5,5,5,5,5,5,5,5,2,
	1,4,4,4,4,4,4,4,4,4,4,4,4,4,5,1,
	1,3,3,3,3,3,3,3,3,3,3,3,3,4,5,1,
	1,7,0,7,7,7,7,7,7,7,7,7,3,4,5,1,
	1,7,0,7,6,7,0,7,6,7,0,7,3,4,5,1,
	1,7,0,7,7,7,7,7,7,7,7,7,3,4,5,1,
	1,0,0,0,0,0,0,0,0,0,0,0,3,4,5,1,
	1,0,0,0,0,0,0,0,0,0,0,1,1,1,5,1,
	1,0,0,7,7,7,0,0,0,0,0,1,0,0,4,1,
	1,0,0,7,3,7,0,0,0,0,0,1,0,0,3,1,
	1,0,0,7,7,7,0,0,0,0,0,1,0,0,0,1,
	1,0,0,0,0,0,0,0,0,1,1,1,0,0,0,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
	2,0,0,0,0,0,0,0,0,1,1,1,0,0,0,2,
	1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1
};

Sector_t g_pSectors[] = {
	{ fix32(1.0f), fix32(3.0f), 0, 0, 0, 5, 256 },
	{ fix32(3.0f), fix32(3.0f), 0, 0, 0, 5, 256 },
	{ fix32(3.0f), fix32(3.0f), 0, 0, 1, 5, 256 },
	{ fix32(1.33f), fix32(3.0f), 2, 0, 2, 5, 256 },
	{ fix32(1.66f), fix32(3.0f), 2, 0, 2, 5, 256 },
	{ fix32(2.0f), fix32(4.0f), 2, 0, 2, 5, 256 },
	{ fix32(1.0f), fix32(2.0f), 0, 0, 4, 5, 256 },
	{ fix32(0.0f), fix32(2.5f), 0, 0, 0, 5, 256 },
};

Texture_t g_Textures[8];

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

	uint32* pTexels = g_Textures[iTexture].m_pData + TexWidth*(TexWidth * u).GetTruncInt();
	uint8* pScreen = (uint8*)(Canvas.m_pPixels + y0*VP_WIDTH + x);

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
	uint8* pScreen = (uint8*)(Canvas.m_pPixels + y0*VP_WIDTH + x);

	for (int i = y1 - y0; i--;)
	{
		register uint32 Color = pTexels[(TexV>>FIX32_FRACBITS)*TexWidth + (TexU>>FIX32_FRACBITS)];

		*(uint32*)pScreen = Color;

		pScreen += Stride;
		TexU += TexUGrad;
		TexV += TexVGrad;
	}
}

void R_DrawHorizontalSpan(int iTexture, int Shade, int x0, int x1, int y)
{
}

void R_RenderColumn(ViewContext_t& ViewContext, uint8* piInitialMapData, int iColumn, int Angle)
{
	const fix32 NearClip(0.1f);

	if (Angle < 0)
		Angle = ANGLE_360 - (-Angle & ANGLE_BITMASK);
	else
		Angle &= ANGLE_BITMASK;

	fix32 VDist;
	fix32 VDistStep;
	fix32 HDist;
	fix32 HDistStep;
	fix32 DistToDepth = DCos(ViewContext.m_Angle - Angle);

	fix32 RayX = ViewContext.m_Pos.x;
	fix32 RayY = ViewContext.m_Pos.y;
	fix32 RayXInt = FFloor(RayX);
	fix32 RayYInt = FFloor(RayY);

	fix32 SinAngle = DSin(Angle);
	fix32 CosAngle = DCos(Angle);
	fvec2 RayDirection(CosAngle, -SinAngle);

	// Calc horizontal step
	if (SinAngle.n != 0)
	{
		fix32 SinAngleRcp = 1 / SinAngle;
		fix32 y = Angle < ANGLE_180 ? RayYInt : RayYInt+1;
		HDist = FAbs((RayY - y) * SinAngleRcp);
		HDistStep = FAbs(SinAngleRcp);
	}
	else
	{
		HDist = FIX32_MAX;
		HDistStep.n = 0;
	}

	// Calc vertical step
	if (CosAngle.n != 0)
	{
		fix32 CosAngleRcp = 1 / CosAngle;
		fix32 x = CosAngle > fix32(0) ? RayXInt+1 : RayXInt;
		VDist = FAbs((RayX - x) * CosAngleRcp);
		VDistStep = FAbs(CosAngleRcp);
	}
	else
	{
		VDist = FIX32_MAX;
		VDistStep.n = 0;
	}

	int MapX = RayXInt.GetTruncInt();
	int MapY = RayYInt.GetTruncInt();
	int MapXStep = RayDirection.x > 0 ? 1 : -1;
	int MapYStep = RayDirection.y > 0 ? 1 : -1;
	int MapYStride = MapYStep * MapWidth;

	int ClipUpper = 0;
	int ClipLower = VP_HEIGHT;
	int HorizonY = (VP_HEIGHT>>1) + ViewContext.m_Shearing.GetTruncInt(); 

	const Sector_t& InitialSector = g_pSectors[*piInitialMapData];
	fix32 LastFloorHeight = InitialSector.m_FloorHeight;
	fix32 LastCeilingHeight = InitialSector.m_CeilingHeight;

	uint8* pMapData = piInitialMapData;

	// Declare temp variables
	bool bFloorVisible;
	bool bCeilingVisible;
	bool bLowerWallVisible;
	bool bUpperWallVisible;

	// Cast ray
	while (ClipUpper < ClipLower)
	{
		bool bYStep = HDist < VDist;
		fix32 ForeDist = FMin(HDist, VDist);

		// Find out if there was a horizontal or vertical grid intersection
		if (bYStep)
		{
			// Horizontal intersection
			MapY += MapYStep;
			HDist += HDistStep;
			pMapData += MapYStride;

			if (MapY < 0 || MapY >= MapHeight)
				break;
		}
		else
		{
			// Vertical intersection
			MapX += MapXStep;
			VDist += VDistStep;
			pMapData += MapXStep;

			if (MapX < 0 || MapX >= MapWidth)
				break;
		}

		// Check for intersection
		const Sector_t& Sector = g_pSectors[*pMapData];

		if (ForeDist > NearClip)
		{
			bFloorVisible = ViewContext.m_Pos.z > LastFloorHeight;
			bCeilingVisible = ViewContext.m_Pos.z < LastCeilingHeight;
			bLowerWallVisible = LastFloorHeight != Sector.m_FloorHeight;
			bUpperWallVisible = LastCeilingHeight != Sector.m_CeilingHeight;

			fix32 ForeDepth = ForeDist * DistToDepth;
			fix32 ForeDepthRcp = WALLSCALE / ForeDepth;

			int LastFloorPixel = ((ViewContext.m_Pos.z - LastFloorHeight) * ForeDepthRcp).GetTruncInt();
			int LastCeilingPixel = ((ViewContext.m_Pos.z - LastCeilingHeight) * ForeDepthRcp).GetTruncInt();

			if (bFloorVisible | bCeilingVisible)								
			{
				if (bFloorVisible)
				{
					// Floor visible
					int y0 = FMax(HorizonY + LastFloorPixel, ClipUpper);
					int y1 = ClipLower;
					if (y0 < ClipLower)
						ClipLower = y0;

					if (y1 > y0)
						ViewContext.AddPlaneSpan(iColumn, y0, y1, 2, LastFloorHeight);
				}
				if (bCeilingVisible)
				{
					// Ceiling visible
					int y0 = ClipUpper;
					int y1 = FMin(HorizonY + LastCeilingPixel, ClipLower);
					if (y1 > ClipUpper)
						ClipUpper = y1;

					if (y1 > y0)
						ViewContext.AddPlaneSpan(iColumn, y0, y1, 1, LastCeilingHeight);
				}
			}
			if (bLowerWallVisible | bUpperWallVisible)
			{
				//fix32 vx = ForeDepth;
				//fix32 vy = vx * fix32(2*iColumn - VP_WIDTH) * FOVSCALE >> 8;
				//fix32 wx = CosAngle*vx - vy*SinAngle + ViewContext.m_Pos.x;
				//fix32 wy = CosAngle*vy + vx*SinAngle - ViewContext.m_Pos.y;
				fix32 WallTexU = bYStep ? FFract(ViewContext.m_Pos.x + ForeDist*RayDirection.x) : FFract(ViewContext.m_Pos.y + ForeDist*RayDirection.y);
				//fix32 WallTexU = bYStep ? FFract(wx) : FFract(wy);

				if (bLowerWallVisible)
				{
					// Lower wall visible				
					int FloorPixel = ((ViewContext.m_Pos.z - Sector.m_FloorHeight) * ForeDepthRcp).GetTruncInt();

					int y0 = HorizonY + FloorPixel;
					int y1 = HorizonY + LastFloorPixel;

					R_DrawVerticalSpan(ClipUpper, ClipLower, Sector.m_iLowerWallTexture, 256, iColumn, y0, y1, WallTexU, 0, FAbs(Sector.m_FloorHeight - LastFloorHeight));

					if (y0 < ClipLower)
						ClipLower = y0;
				}
				if (bUpperWallVisible)
				{
					// Upper wall visible				
					int CeilingPixel = ((ViewContext.m_Pos.z - Sector.m_CeilingHeight) * ForeDepthRcp).GetTruncInt();

					int y0 = HorizonY + LastCeilingPixel;
					int y1 = HorizonY + CeilingPixel;

					R_DrawVerticalSpan(ClipUpper, ClipLower, Sector.m_iUpperWallTexture, 256, iColumn, y0, y1, WallTexU, 0, FAbs(Sector.m_CeilingHeight - LastCeilingHeight));

					if (y1 > ClipUpper)
						ClipUpper = y1;
				}
			}
		}

		LastCeilingHeight = Sector.m_CeilingHeight;
		LastFloorHeight = Sector.m_FloorHeight;
	}
}

void R_RenderPlanes(ViewContext_t& ViewContext)
{
	// Render floor and ceiling as horizontal spans with constant Z

	int HorizonY = (VP_HEIGHT>>1) + ViewContext.m_Shearing.GetTruncInt();

	fix32 SinAngle = DSin(ViewContext.m_Angle);
	fix32 CosAngle = DCos(ViewContext.m_Angle);

	FRandom Rnd;
	Rnd.Seed(0);

	for (int i = ViewContext.m_Planes.GetSize(); i--;)
	{
		const RasterPlane_t* pPlane = ViewContext.m_Planes[i];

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

			fix32 Height = ViewContext.m_Pos.z - pPlane->m_Height;

			for (int y = y0; y < y1; y++)
			{
				fix32 vx = Height * WALLSCALE / (y - HorizonY);
				fix32 vy = vx * fix32(2*x - VP_WIDTH) * FOVSCALE >> 8;

				fix32 wx = CosAngle*vx - vy*SinAngle + ViewContext.m_Pos.x;
				fix32 wy = CosAngle*vy + vx*SinAngle - ViewContext.m_Pos.y;

				int u = (TexWidth * FFract(wx)).GetTruncInt();
				int v = (TexHeight * FFract(wy)).GetTruncInt();

				uint32 Texel = pTexData[v*TexWidth + u];

				Canvas.SetPixel(x, y, Color);
			}
		}
	}

}

void R_RenderWorld(ViewContext_t& ViewContext)
{
	int MapX = ViewContext.m_Pos.x.GetTruncInt();
	int MapY = ViewContext.m_Pos.y.GetTruncInt();

	uint8* pInitialMapData = g_pMapData + MapY*MapWidth+MapX;

	for (int x = 0; x < VP_WIDTH; x++)
	{
		int Angle = ViewContext.m_Angle + (x - VP_WIDTH/2) * VP_HFOV/VP_WIDTH;
		R_RenderColumn(ViewContext, pInitialMapData, x, Angle);
	}

	R_RenderPlanes(ViewContext);
}


#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <windows.h>
bool IsKeyDown(int Key)
{
	return (GetAsyncKeyState(Key) & 0x8000) != 0;
}

int main()
{
	ptc_open("doom technology test", VP_WIDTH, VP_HEIGHT);

	Canvas.Clear();

	g_Textures[0].Load("redbrick.png");
	g_Textures[1].Load("eagle.png");
	g_Textures[2].Load("greystone.png");
	g_Textures[3].Load("colorstone.png");
	g_Textures[4].Load("bluestone.png");
	g_Textures[5].Load("wood.png");

	ViewContext_t View;

	FTimer TimerFPS;
	FTimer TimerRFPS;
	fix32 dT = 0;

	fvec3 PlayerPos = vec3(8, 8, 1.5f);
	fvec3 PlayerVel;
	fix32 PlayerAngle = 0;
	fix32 PlayerAngleVel = 0;

	const fix32 WalkSpeed(0.35f);
	const fix32 WalkDamping(5.0f);
	const fix32 LookSpeed(0.15f);
	const fix32 LookDamping(10.0f);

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

			int PlayerAngleInt = PlayerAngle.GetTruncInt();

			if (IsKeyDown('W'))
				PlayerVel += WalkSpeed * fvec3(DCos(PlayerAngleInt), -DSin(PlayerAngleInt), 0);
			if (IsKeyDown('S'))
				PlayerVel -= WalkSpeed * fvec3(DCos(PlayerAngleInt), -DSin(PlayerAngleInt), 0);
			if (IsKeyDown('Q'))
				PlayerVel -= WalkSpeed * fvec3(DCos(PlayerAngleInt+ANGLE_90), -DSin(PlayerAngleInt+ANGLE_90), 0);
			if (IsKeyDown('E'))
				PlayerVel += WalkSpeed * fvec3(DCos(PlayerAngleInt+ANGLE_90), -DSin(PlayerAngleInt+ANGLE_90), 0);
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

			if (View.m_Shearing != WantedShearing)
				View.m_Shearing = FLerp(View.m_Shearing, WantedShearing, 5*dT);

			if (PlayerVel.x != 0 || PlayerVel.y != 0 || PlayerVel.z != 0)
			{
				fvec3 NewPos = PlayerPos + dT * PlayerVel;
				int iSector = g_pMapData[NewPos.y.GetTruncInt()*16 + NewPos.x.GetTruncInt()];
				if (iSector >= 0)
				{
					fix32 HeightDiff = g_pSectors[iSector].m_FloorHeight - (PlayerPos.z - fix32(0.5f));
					if (HeightDiff < fix32(0.4f))
						PlayerPos = NewPos;
				}
				else
					PlayerPos = NewPos;
			}

			if (PlayerAngleVel != 0)
				PlayerAngle += dT * PlayerAngleVel;
		}

		{
			int iSector = g_pMapData[(int)PlayerPos.y.GetTruncInt()*16 + (int)PlayerPos.x.GetTruncInt()];
			fix32 NewZ = fix32(0.5f);

			if (iSector >= 0 && g_pSectors[iSector].m_FloorHeight < g_pSectors[iSector].m_CeilingHeight)
				NewZ = g_pSectors[iSector].m_FloorHeight + fix32(0.5f);

			PlayerPos.z = FLerp(PlayerPos.z, NewZ, 10*dT);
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
					if (pMapData[y*16+x])
						Color = 0xff808080;
					else
						Color = 0xff101010;
					
					Canvas.Rect(16*x+1, 16*y+1, 16*x+15, 16*y+15, Color);
				}
			}

			int vx = (16*PlayerPos.x).GetTruncInt();
			int vy = (16*PlayerPos.y).GetTruncInt();
			Canvas.Rect(vx, vy, vx+1,vy+1, 0xffff0000);
		}
#endif

		// Raycast view
		{
			TimerFPS.Start();
			View.InitFrame();
			View.m_Pos = PlayerPos;
			View.m_Angle = PlayerAngle.GetTruncInt();

			R_RenderWorld(View);

			TimerFPS.Stop();
		}

		Canvas.Display();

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

	ptc_close();

	return 0;
}
