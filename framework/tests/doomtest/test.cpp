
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

const int VpWidth = 700;
const int VpHeight = 400;

const int ANGLE_0	= 0;
const int ANGLE_90	= 1024;
const int ANGLE_180	= 2048;
const int ANGLE_270	= 3072;
const int ANGLE_360	= 4096;
const int ANGLE_BITMASK = ANGLE_360-1;

typedef TVector2<fix32> fvec2;
typedef TVector3<fix32> fvec3;

class DCanvas
{
public:
	DCanvas()
	{
		m_pPixels = FNew uint32 [VpWidth * VpHeight];
	}

	~DCanvas()
	{
		FDelete [] m_pPixels;
	}

	void Clear()
	{
		FMemZero(m_pPixels, VpWidth*VpHeight*4);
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
		m_pPixels[y*VpWidth+x] = Color;
	}
	F_FORCEINLINE void SetPixelSafe(int x, int y, uint32 Color)
	{
		if (x >= 0 && x < VpWidth && y >= 0 && y < VpHeight)
			m_pPixels[y*VpWidth+x] = Color;
	}
	F_FORCEINLINE void SetPixelSafe(int x, int y, int r, int g, int b)
	{
		SetPixelSafe(x, y, b | (g<<8) | (r<<16));
	}

	uint32* m_pPixels;
} Canvas;

class DTexture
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

	int m_Width;
	int m_Height;
	uint32* m_pData;
};

struct DViewContext
{
	DViewContext()
	{
		m_Angle = 0;
		m_Shearing = 0;
	}

	void InitFrame()
	{
	}

	fvec3 m_Pos;
	int32 m_Angle;
	fix32 m_Shearing;
};

struct DSector
{
	fix32 m_FloorHeight;
	fix32 m_CeilingHeight;

	int16 m_iWallTexture;
	int16 m_iFloorTexture;
	int16 m_iCeilingTexture;
};

const int MapWidth = 16;
const int MapHeight = 16;
uint8 g_pMapData[] = {
	1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,
	2,5,5,5,5,5,5,5,5,5,5,5,5,5,5,2,
	1,4,4,4,4,4,4,4,4,4,4,4,4,4,5,1,
	1,3,3,3,3,3,3,3,3,3,3,3,3,4,5,1,
	1,7,7,7,7,7,7,7,7,7,7,7,3,4,5,1,
	1,7,0,7,6,7,0,7,6,7,0,7,3,4,5,1,
	1,7,7,7,7,7,7,7,7,7,7,7,3,4,5,1,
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

DSector g_pSectors[] = {
	{ fix32(1.0f), fix32(3.0f), 0, 2, 3 },
	{ fix32(3.0f), fix32(3.0f), 0, 2, 3 },
	{ fix32(3.0f), fix32(3.0f), 1, 2, 3 },
	{ fix32(1.33f), fix32(3.0f), 2, 2, 3 },
	{ fix32(1.66f), fix32(3.0f), 2, 2, 3 },
	{ fix32(1.99f), fix32(3.0f), 2, 2, 3 },
	{ fix32(8.0f), fix32(3.0f), 0, 2, 3 },
	{ fix32(0.0f), fix32(3.0f), 0, 2, 3 },
};

DTexture g_Textures[8];

F_FORCEINLINE fix32 DSin(int Angle) { return fix32(FSin(Angle * (F_FP32_PI2/ANGLE_360))); }
F_FORCEINLINE fix32 DCos(int Angle) { return fix32(FCos(Angle * (F_FP32_PI2/ANGLE_360))); }

void R_DrawVerticalSpan(int ClipUpper, int ClipLower, int x, int y0, int y1, int iTexture, fix32 u, fix32 v0, fix32 v1)
{
	if (y0 >= y1 || y0 >= ClipLower || y1 <= ClipUpper)
		return;

	int TexWidth = g_Textures[iTexture].m_Width;
	int TexHeight = g_Textures[iTexture].m_Height;
	int RepeatBitmask = TexHeight-1;
	uint32* pData = g_Textures[iTexture].m_pData + TexWidth*(TexWidth * u).GetTruncInt();

	int TexU = v0.n * TexHeight;
	int TexUGrad = (TexHeight * (v1.n - v0.n)) / (y1 - y0);

	if (y0 < ClipUpper)
	{
		TexU = (ClipUpper - y0) * TexUGrad; 
		y0 = 0;
	}
	if (y1 > ClipLower)
		y1 = ClipLower;

	uint32* pScreen = Canvas.m_pPixels + y0*VpWidth + x;

	for (int i = y1 - y0; i--;)
	{
		*pScreen = pData[(TexU>>FIX32_FRACBITS)&RepeatBitmask];
		pScreen += VpWidth;
		TexU += TexUGrad;
	}
}

void R_RenderColumn(const DViewContext& View, uint8* piInitialSector, int iColumn, int Angle)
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
	fix32 DistToZ = DCos(View.m_Angle - Angle);

	fix32 RayX = View.m_Pos.x;
	fix32 RayY = View.m_Pos.y;
	fix32 RayXInt = FFloor(RayX);
	fix32 RayYInt = FFloor(RayY);

	fix32 SinAngle = DSin(Angle);
	fix32 CosAngle = DCos(Angle);
	fvec2 RayDirection(CosAngle, -SinAngle);

	// Calc horizontal step
	if (SinAngle != 0)
	{
		fix32 SinAngleRcp = 1 / SinAngle;
		fix32 y = Angle < ANGLE_180 ? RayYInt : RayYInt+1;
		HDist = FAbs((RayY - y) * SinAngleRcp);
		HDistStep = FAbs(SinAngleRcp);
	}
	else
	{
		HDist = FIX32_MAX;
		HDistStep = 0;
	}

	// Calc vertical step
	if (CosAngle != 0)
	{
		fix32 CosAngleRcp = 1 / CosAngle;
		fix32 x = CosAngle > 0 ? RayXInt+1 : RayXInt;
		VDist = FAbs((RayX - x) * CosAngleRcp);
		VDistStep = FAbs(CosAngleRcp);
	}
	else
	{
		VDist = FIX32_MAX;
		VDistStep = 0;
	}

	int MapX = RayXInt.GetTruncInt();
	int MapY = RayYInt.GetTruncInt();
	int MapXStep = RayDirection.x > 0 ? 1 : -1;
	int MapYStep = RayDirection.y > 0 ? 1 : -1;
	int MapYStride = MapYStep * MapWidth;

	int ClipUpper = 0;
	int ClipLower = VpHeight;
	int HorizonY = (VpHeight>>1) + View.m_Shearing.GetTruncInt(); 
	int y0, y1;

	const DSector& InitialSector = g_pSectors[*piInitialSector];

	fix32 LastFloorHeight = InitialSector.m_FloorHeight;
	fix32 LastCeilingHeight = InitialSector.m_CeilingHeight;

	uint8* piSector = piInitialSector;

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
			piSector += MapYStride;

			if (MapY < 0 || MapY >= MapHeight)
				break;
		}
		else
		{
			// Vertical intersection
			MapX += MapXStep;
			VDist += VDistStep;
			piSector += MapXStep;

			if (MapX < 0 || MapX >= MapWidth)
				break;
		}

		// Check for intersection
		const DSector& Sector = g_pSectors[*piSector];
		{
			bool bFloorVisible = View.m_Pos.z > Sector.m_FloorHeight;
			bool bCeilingVisible = View.m_Pos.z < Sector.m_CeilingHeight;
			bool bLowerWallVisible = LastFloorHeight != Sector.m_FloorHeight;
			bool bUpperWallVisible = LastCeilingHeight != Sector.m_CeilingHeight;

			if (ForeDist > NearClip && bLowerWallVisible)
			{
				// Lower wall visible				
				fix32 ForeDistZ = ForeDist * DistToZ;
				fix32 FloorHeight = Sector.m_FloorHeight;

				int PixelHeight = (512 * (View.m_Pos.z - FloorHeight) / ForeDistZ).GetTruncInt();
				int PixelHeight2 = (512 * (View.m_Pos.z - LastFloorHeight) / ForeDistZ).GetTruncInt();

				y0 = HorizonY + PixelHeight;
				y1 = HorizonY + PixelHeight2;

				fix32 IntersectX = View.m_Pos.x + ForeDist*RayDirection.x;
				fix32 IntersectY = View.m_Pos.y + ForeDist*RayDirection.y;

				fix32 TexU = bYStep ? FFract(IntersectX) : FFract(IntersectY);

				R_DrawVerticalSpan(ClipUpper, ClipLower, iColumn, y0, y1, Sector.m_iWallTexture, TexU, 0, FAbs(FloorHeight - LastFloorHeight));

				if (y0 < ClipLower)
					ClipLower = y0;
			}
			if (bFloorVisible || bCeilingVisible)
			{
				fix32 BackDistZ = FMin(HDist, VDist) * DistToZ;
				fix32 ForeDistZ = ForeDist * DistToZ;

				if (bFloorVisible)
				{
					// Floor visible
					int PixelHeight = (512 * (View.m_Pos.z - Sector.m_FloorHeight) / BackDistZ).GetTruncInt();

					y0 = FMax(HorizonY + PixelHeight, ClipUpper);
					y1 = ClipLower;

					if (y0 < ClipLower)
						ClipLower = y0;

					for (int y = y0; y < y1; y++)
						Canvas.SetPixel(iColumn, y, 0xff808080);
				}
			}
		}

		LastCeilingHeight = Sector.m_CeilingHeight;
		LastFloorHeight = Sector.m_FloorHeight;
	}
}

void R_RenderWorld(DViewContext& View)
{
	int MapX = View.m_Pos.x.GetTruncInt();
	int MapY = View.m_Pos.y.GetTruncInt();

	uint8* piInitialSector = g_pMapData + MapY*MapWidth+MapX;

	for (int x = 0; x < VpWidth; x++)
	{
		int Angle = View.m_Angle + x - VpWidth / 2;
		R_RenderColumn(View, piInitialSector, x, Angle);
	}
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
	ptc_open("doom technology test", VpWidth, VpHeight);

	Canvas.Clear();

	g_Textures[0].Load("redbrick.png");
	g_Textures[1].Load("eagle.png");
	g_Textures[2].Load("greystone.png");
	g_Textures[3].Load("colorstone.png");
	g_Textures[4].Load("blurstone.png");
	g_Textures[5].Load("wood.png");

	DViewContext View;
	View.m_Pos = vec3(8, 8, 1.5f);
	View.m_Angle = 0;

	FTimer TimerFPS;
	FTimer TimerRFPS;
	fix32 dT = 0;

	do
	{
		TimerRFPS.Start();

		// Input
		{
			FStepInfo StepInfo;
			NInputKit::Update(StepInfo);

			fvec3 Move;
			fix32 WantedShearing = 0;

			if (IsKeyDown('W'))
				Move += dT*4 * fvec3(DCos(View.m_Angle), -DSin(View.m_Angle), 0);
			if (IsKeyDown('S'))
				Move -= dT*4 * fvec3(DCos(View.m_Angle), -DSin(View.m_Angle), 0);
			if (IsKeyDown('Q'))
				Move -= dT*4 * fvec3(DCos(View.m_Angle+ANGLE_90), -DSin(View.m_Angle+ANGLE_90), 0);
			if (IsKeyDown('E'))
				Move += dT*4 * fvec3(DCos(View.m_Angle+ANGLE_90), -DSin(View.m_Angle+ANGLE_90), 0);
			if (IsKeyDown('R'))
				Move.z += dT*2;
			if (IsKeyDown('F'))
				Move.z -= dT*2;
			if (IsKeyDown('A'))
				View.m_Angle -= (dT*ANGLE_90).GetTruncInt();
			if (IsKeyDown('D'))
				View.m_Angle += (dT*ANGLE_90).GetTruncInt();
			if (IsKeyDown('T'))
				WantedShearing += 200;
			if (IsKeyDown('G'))
				WantedShearing -= 200;

			if (View.m_Shearing != WantedShearing)
				View.m_Shearing = Lerp(View.m_Shearing, WantedShearing, 5*dT);

			if (Move.x != 0 || Move.y != 0 || Move.z != 0)
			{
				fvec3 NewPos = View.m_Pos + Move;
				int iSector = g_pMapData[NewPos.y.GetTruncInt()*16 + NewPos.x.GetTruncInt()];
				if (iSector >= 0)
				{
					fix32 HeightDiff = g_pSectors[iSector].m_FloorHeight - (View.m_Pos.z - fix32(0.5f));
					if (HeightDiff < fix32(0.4f))
						View.m_Pos += Move;
				}
				else
					View.m_Pos += Move;
			}
		}

		{
			int iSector = g_pMapData[(int)View.m_Pos.y.GetTruncInt()*16 + (int)View.m_Pos.x.GetTruncInt()];
			fix32 NewZ = fix32(0.5f);

			if (iSector >= 0 && g_pSectors[iSector].m_FloorHeight < g_pSectors[iSector].m_CeilingHeight)
				NewZ = g_pSectors[iSector].m_FloorHeight + fix32(0.5f);

			View.m_Pos.z = Lerp(View.m_Pos.z, NewZ, 10*dT);
			//View.m_Pos.z += 0.1f*FSin(2*FGetTime32());
		}

		Canvas.Clear();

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

			int vx = (16*View.m_Pos.x).GetTruncInt();
			int vy = (16*View.m_Pos.y).GetTruncInt();
			Canvas.Rect(vx, vy, vx+1,vy+1, 0xffff0000);
		}
#endif

		// Raycast view
		{
			TimerFPS.Start();
			View.InitFrame();

			R_RenderWorld(View);

			TimerFPS.Stop();
		}

		Canvas.Display();

#ifdef F_ENABLE_PROFILER
		FProfiler::Reset();
#endif
		FThread_Sleep(0.001f);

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
