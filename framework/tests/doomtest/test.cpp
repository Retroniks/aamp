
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
const fp32 VpAspect = (fp32)VpWidth / (fp32)VpHeight;
const fp32 VFov = F_FP32_PI * 0.2f;

const int ANGLE_0	= 0;
const int ANGLE_90	= 1024;
const int ANGLE_180	= 2048;
const int ANGLE_270	= 3072;
const int ANGLE_360	= 4096;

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
	void InitFrame()
	{
		m_ClipUpper.SetSize(VpWidth);
		m_ClipLower.SetSize(VpWidth);
	}

	vec3 m_Pos;
	int32 m_Angle;

	// Column clipping
	FArrayPOD<int> m_ClipUpper;
	FArrayPOD<int> m_ClipLower;
};

struct DSector
{
	fp32 m_FloorHeight;
	fp32 m_CeilingHeight;

	int16 m_iWallTexture;
	int16 m_iFloorTexture;
	int16 m_iCeilingTexture;
};

uint8 pMapData[] = {
	1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,
	2,4,5,5,5,5,5,5,5,5,5,5,5,5,5,2,
	1,3,0,0,0,0,0,0,0,0,0,0,0,0,5,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,0,5,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,0,5,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,0,5,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,0,5,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,3,4,1,
	1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,
	1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,
	1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,
	1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,
	1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,
	1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
	2,0,0,0,0,0,0,0,0,0,0,1,0,0,0,2,
	1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1
};

DSector pSectors[] = {
	{ 2.0f, 2.0f, 0, 2, 3 },
	{ 2.0f, 2.0f, 1, 2, 3 },
	{ 0.33f, 2.0f, 2, 2, 3 },
	{ 0.66f, 2.0f, 2, 2, 3 },
	{ 0.99f, 2.0f, 2, 2, 3 },
};

DTexture Textures[8];

F_FORCEINLINE fp32 DSin(int Angle) { return FSin(Angle * (F_FP32_PI2/ANGLE_360)); }
F_FORCEINLINE fp32 DCos(int Angle) { return FCos(Angle * (F_FP32_PI2/ANGLE_360)); }

void DrawColumn(int ClipUpper, int ClipLower, int x, int y0, int y1, int iTexture, fp32 u, fp32 v0, fp32 v1)
{
	if (y0 >= y1 || y0 >= ClipLower || y1 <= ClipUpper)
		return;

	int tw = Textures[iTexture].m_Width;
	int th = Textures[iTexture].m_Height;
	int RepeatBitmask = th-1;
	uint32* pData = Textures[iTexture].m_pData + int(tw * u)*tw;

	int ty = int(v0 * th);
	int tystep = (int(th*(v1-v0))<<16) / (y1 - y0);

	if (y0 < 0)
	{
		ty = -y0 * tystep; 
		y0 = 0;
	}
	if (y1 > ClipLower)
		y1 = ClipLower;

	uint32* pScreen = Canvas.m_pPixels + y0*VpWidth + x;

	for (int i = y1 - y0; i--;)
	{
		*pScreen = pData[(ty>>16)&RepeatBitmask];
		pScreen += VpWidth;
		ty += tystep;
	}
}

void Raycast(const DViewContext& View, int iColumn, int Angle)
{
	while (Angle < 0)
		Angle += ANGLE_360;
	while (Angle > ANGLE_360)
		Angle -= ANGLE_360;

	fp32 VDist;
	fp32 VDistStep;
	fp32 HDist;
	fp32 HDistStep;

	fp32 RayX = View.m_Pos.x;
	fp32 RayY = View.m_Pos.y;
	fp32 RayXInt = FFloor(RayX);
	fp32 RayYInt = FFloor(RayY);

	fp32 SinAngle = DSin(Angle);
	fp32 CosAngle = DCos(Angle);

	// Initialize horizontal intersection
	if (Angle == ANGLE_0 || Angle == ANGLE_180)
	{
		HDist = F_FP32_MAX;
		HDistStep = 0;
	}
	else
	{
		fp32 SinAngleRcp = 1.0f / SinAngle;
		fp32 y = Angle < ANGLE_180 ? RayYInt : RayYInt+1;
		HDist = FAbs( (RayY - y) * SinAngleRcp );
		HDistStep = FAbs(SinAngleRcp);
	}

	// Initialize vertical intersection
	if (Angle == ANGLE_90 || Angle == ANGLE_270)
	{
		VDist = F_FP32_MAX;
		VDistStep = 0;
	}
	else
	{
		fp32 CosAngleRcp = 1.0f / CosAngle;
		fp32 x = CosAngle > 0 ? RayXInt+1 : RayXInt;
		VDist = FAbs((RayX - x) * CosAngleRcp);
		VDistStep = FAbs(CosAngleRcp);
	}

	// Initialize variables
	vec2 RayDirection(CosAngle, -SinAngle);
	int x = (int)RayXInt;
	int y = (int)RayYInt;
	int XStep = RayDirection.x > 0 ? 1 : -1;
	int YStep = RayDirection.y > 0 ? 1 : -1;
	int Width = 16;
	int Height = 16;

	int ClipUpper = 0;
	int ClipLower = VpHeight;

	// Cast ray
	while (ClipUpper < ClipLower)
	{
		fp32 PrevDist = FMin(HDist, VDist);
		bool bYStep = HDist < VDist;

		// Find out if there was a horizontal or vertical grid intersection
		if (bYStep)
		{
			// Horizontal intersection
			y += YStep;
			HDist += HDistStep;
		}
		else
		{
			// Vertical intersection
			x += XStep;
			VDist += VDistStep;
		}

		// Check for intersection
		uint8 MapData = pMapData[y*Width+x];

		if (MapData > 0)
		{
			const DSector& Sector = pSectors[MapData-1];

			fp32 DistCorrection = DCos(View.m_Angle - Angle);
			fp32 ForeDist = PrevDist;
			fp32 ForeDistCorrected = ForeDist * DistCorrection;

			bool bFloorVisible = View.m_Pos.z > Sector.m_FloorHeight;
			bool bCeilingVisible = View.m_Pos.z < Sector.m_CeilingHeight;

			if (bFloorVisible || bCeilingVisible)
			{
				fp32 BackDist = FMin(HDist, VDist);
				fp32 BackDistCorrected = BackDist * DistCorrection;

				//int PixelHeight = int(256 / ForeDistCorrected);

				if (bFloorVisible)
				{
					// Floor visible
				}
				if (bCeilingVisible)
				{
					// Ceiling visible
				}
			}
			if (1)
			{
				// Lower wall visible
				fp32 px = View.m_Pos.x + ForeDist*RayDirection.x;
				fp32 py = View.m_Pos.y + ForeDist*RayDirection.y;

				fp32 WallHeight = Sector.m_FloorHeight;

				int PixelHeight = int(512 * WallHeight / ForeDistCorrected);
				int po = int(512 * View.m_Pos.z / ForeDistCorrected);

				fp32 tx = bYStep ? FFract(px) : FFract(py);

				int y0 = VpHeight/2-PixelHeight+po;
				int y1 = VpHeight/2+po;

				fp32 u0 = 0.0f;

				DrawColumn(ClipUpper, ClipLower, iColumn, y0, y1, Sector.m_iWallTexture, tx, u0, WallHeight);

				if (y0 < ClipLower)
					ClipLower = y0;

				if (WallHeight >= 1.0f)
					return;
			}
		}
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

	Textures[0].Load("redbrick.png");
	Textures[1].Load("eagle.png");
	Textures[2].Load("greystone.png");
	Textures[3].Load("colorstone.png");
	Textures[4].Load("blurstone.png");
	Textures[5].Load("wood.png");

	FPlane Plane(vec3(0.0f), vec3(0, 1, 0));

	DViewContext View;
	View.m_Pos = vec3(8, 8, 0.5f);
	View.m_Angle = 0;

	FTimer TimerFPS;
	FTimer TimerRFPS;
	fp32 dT = 0.0f;

	do
	{
		TimerRFPS.Start();

		// Input
		{
			FStepInfo StepInfo;
			NInputKit::Update(StepInfo);

			vec3 Move;

			if (IsKeyDown('W'))
				Move += dT*8 * vec3(DCos(View.m_Angle), -DSin(View.m_Angle), 0.0f);
			if (IsKeyDown('S'))
				Move -= dT*8 * vec3(DCos(View.m_Angle), -DSin(View.m_Angle), 0.0f);
			if (IsKeyDown('Q'))
				Move -= dT*4 * vec3(DCos(View.m_Angle+ANGLE_90), -DSin(View.m_Angle+ANGLE_90), 0.0f);
			if (IsKeyDown('E'))
				Move += dT*4 * vec3(DCos(View.m_Angle+ANGLE_90), -DSin(View.m_Angle+ANGLE_90), 0.0f);
			if (IsKeyDown('R'))
				Move.z += dT*2;
			if (IsKeyDown('F'))
				Move.z -= dT*2;
			if (IsKeyDown('A'))
				View.m_Angle -= FRoundInt(dT*ANGLE_180);
			if (IsKeyDown('D'))
				View.m_Angle += FRoundInt(dT*ANGLE_180);

			if (Move.x != 0.0f || Move.y != 0.0f || Move.z != 0.0f)
			{
				vec3 NewPos = View.m_Pos + Move*4;
				int iSector = pMapData[(int)NewPos.y*16 + (int)NewPos.x]-1;
				fp32 HeightDiff = pSectors[iSector].m_FloorHeight - (View.m_Pos.z - 0.5f);
				if (HeightDiff < 0.4f)
					View.m_Pos += Move;
			}
		}

		{
			int iSector = pMapData[(int)View.m_Pos.y*16 + (int)View.m_Pos.x]-1;

			fp32 NewZ = 0.5f;

			if (pSectors[iSector].m_FloorHeight < pSectors[iSector].m_CeilingHeight)
				NewZ = pSectors[iSector].m_FloorHeight + 0.5f;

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

			int vx = int(16*View.m_Pos.x);
			int vy = int(16*View.m_Pos.y);
			
			Canvas.Rect(vx, vy, vx+1,vy+1, 0xffff0000);
		}
#endif

		// Raycast view
		{
			TimerFPS.Start();
			View.InitFrame();

			for (int x = 0; x < VpWidth; x++)
			{
				int Angle = View.m_Angle + x - VpWidth / 2;
				Raycast(View, x, Angle);
			}
		
			TimerFPS.Stop();
		}

		Canvas.Display();

#ifdef F_ENABLE_PROFILER
		FProfiler::Reset();
#endif

		dT = TimerRFPS.Reset();

		FTraceMsg("SPF: %.2f ms, Real SPF: %.2f ms\n", TimerFPS.Reset()*1000, dT*1000);
	}
	while (!IsKeyDown('P'));

	ptc_close();

	return 0;
}
