#include <cmath>
#include <framework/base/random/random.h>
#include <framework/base/math/vectormath.h>
#include "render.h"

//#define DEBUG_PLANE_RENDERING

const fp32 NEARCLIP = 1.0f;

// ----------------------------------------------------------------
// Function:	DRenderContext
// Description: N/A
// ----------------------------------------------------------------
DRenderContext::DRenderContext()
{
	m_Heap.Create(F_KIBIBYTES(512));
}

// ----------------------------------------------------------------
// Function:	~DRenderContext
// Description: N/A
// ----------------------------------------------------------------
DRenderContext::~DRenderContext()
{
}

// ----------------------------------------------------------------
// Function:	BeginFrame
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::BeginFrame(const DFramebuffer& Framebuffer, const DRenderView* pView)
{
	m_Framebuffer = Framebuffer;
	m_pView = pView;
	m_ColumnsDone = 0;
	m_Stat_SubsectorsRendered = 0;
	m_Stat_NodesTraversed = 0;

	for (int i = 0; i < VP_WIDTH; i++)
	{
		m_Clip[i].m_Upper = 0;
		m_Clip[i].m_Lower = VP_HEIGHT;
	}
}

// ----------------------------------------------------------------
// Function:	EndFrame
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::EndFrame()
{
	RenderPlanes();

	m_pView = 0x0;
	m_Heap.Rewind();
	m_Planes.Clear();
}

// ----------------------------------------------------------------
// Function:	AddPlaneColumn
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::AddPlaneColumn(int x, int y0, int y1, fp32 Height, DTexture* pTexture, uint8 LightLevel)
{
	F_ASSERT(x >= 0 && x < VP_WIDTH && y0 < y1 && y0 >= 0 && y1 <= VP_HEIGHT);

	DRasterPlane* pPlane = 0x0;
	int ColumnYMin, ColumnYMax;
	int nPlanes = m_Planes.GetNum();

	for (int i = 0; i < nPlanes; i++)
	{
		DRasterPlane* pPlane2 = m_Planes[i];
		pPlane2->GetColumnSpan(x, ColumnYMin, ColumnYMax);

		if (pPlane2->m_LightLevel == LightLevel &&
			pPlane2->m_Height == Height &&
			pPlane2->m_pTexture == pTexture &&
			(ColumnYMax < ColumnYMin /*|| // Column is unused in this plane
			ColumnYMax == y0 ||
			ColumnYMin == y1*/))
		{
			pPlane = pPlane2;
			break;
		}
	}

	if (!pPlane)
	{
		pPlane = m_Heap.New<DRasterPlane>();
		pPlane->m_Height = Height;
		pPlane->m_pTexture = pTexture;
		pPlane->m_LightLevel = LightLevel;
		m_Planes.PushBack(pPlane);
	}

	pPlane->m_XMin = FMin(pPlane->m_XMin, x);
	pPlane->m_XMax = FMax(pPlane->m_XMax, x+1);
	pPlane->m_YMin = FMin(pPlane->m_YMin, y0);
	pPlane->m_YMax = FMax(pPlane->m_YMax, y1);
	pPlane->ExpandColumnSpan(x, y0, y1);
}

// ----------------------------------------------------------------
// Function:	RenderPlanes
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::RenderPlanes()
{
	fp32 Horizon = m_pView->GetShearing() - VP_HEIGHT/2;
	fp32 SinAngle = m_pView->GetAngleSin();
	fp32 CosAngle = m_pView->GetAngleCos();

	uint32 const* F_RESTRICT pPalette = (const uint32*)m_pPalette->m_Data;

#ifdef DEBUG_PLANE_RENDERING
	FRandom Rnd;
	Rnd.Seed(0);
#endif

	fp32 ViewPosX = m_pView->GetPosition().x;
	fp32 ViewPosY = m_pView->GetPosition().y;

	for (int i = m_Planes.GetNum(); i--;)
	{
		const DRasterPlane* pPlane = m_Planes[i];
		const DTexture* pTexture = pPlane->m_pTexture;

		int TexWidth = pTexture->m_Width;
		int TexHeight = pTexture->m_Height;
		int TexHeightBit = pTexture->m_HeightBit;

		int SxMin = pPlane->m_XMin;
		int SxMax = pPlane->m_XMax;
		int SyMin = pPlane->m_YMin;
		int SyMax = pPlane->m_YMax;

		int Stride = VP_WIDTH + SxMin - SxMax;

		uint8 const* F_RESTRICT pTexel = pTexture->m_pData;
		uint8 const* F_RESTRICT pColorMap = m_pColorMap->m_Data[pPlane->m_LightLevel];
		int32 const* F_RESTRICT pColumnSpan = pPlane->m_ColumnSpan;
		uint32* F_RESTRICT pScreen = m_Framebuffer.m_pPixels + SyMin*VP_WIDTH + SxMin;

		// Render sky
		if (pTexture->m_bSky)
		{
			fp32 ViewAngle = m_pView->GetAngle();
			while (ViewAngle < 0)
				ViewAngle += FMath::Numbers<fp32>::PI;

			int SkyOffsetX = int(pTexture->m_Width * ViewAngle * FMath::Numbers<fp32>::PI_RCP);

			for (int Sy = SyMin; Sy < SyMax; Sy++)
			{
				int	Tv = (Sy>>2) & 127;

				for (int Sx = SxMin; Sx < SxMax; Sx++)
				{
					int32 ColumnSpan = pColumnSpan[Sx];

					if (Sy < (ColumnSpan & 0xFFFF) && Sy >= (ColumnSpan >> 16))
					{
						int	Tu = ((Sx>>2) + SkyOffsetX) & 255;
						uint8 Texel = pTexel[(Tv << 8) + Tu];
						*pScreen = pPalette[Texel];
					}

					pScreen++;
				}

				pScreen += Stride;
			}

			continue;
		}

		// Render floor/ceiling
		fp32 ProjXMin = fp32(SxMin - VP_WIDTH/2) * (2.0f / (VP_WIDTH*VP_PROJCOEFF_X));
		fp32 ProjXMax = fp32(SxMax - VP_WIDTH/2) * (2.0f / (VP_WIDTH*VP_PROJCOEFF_X));
		fp32 WidthRcp = 1.0f / (SxMax - SxMin);
		fp32 Numenator = pPlane->m_Height * (VP_HEIGHT*VP_PROJCOEFF_Y / 2);

		int TvShift = 16 - TexHeightBit;
		int TvMask = (TexHeight-1) << TexHeightBit;
		int TuMask = TexWidth-1;

#ifdef DEBUG_PLANE_RENDERING
		uint32 Color = Rnd.RandomUInt32();
#endif

		for (int Sy = SyMin; Sy < SyMax; Sy++)
		{
			// Project Sy and SxMin to view-space
			fp32 Vz = Numenator / (Sy + Horizon);
			fp32 VxMin = Vz * ProjXMin;
			fp32 VxMax = Vz * ProjXMax;
			fp32 VzGrad = (VxMax - VxMin) * WidthRcp;

			// Transform to world-space
			fp32 Wx = CosAngle*Vz - VxMin*SinAngle - ViewPosY;
			fp32 Wz = CosAngle*VxMin + Vz*SinAngle - ViewPosX;
			fp32 WxGrad = -VzGrad*SinAngle;
			fp32 WzGrad = VzGrad*CosAngle;

			// Compute initial texture coordinates and gradients in fixed point
			const fp32 TcScale = 0x10000 / 64;
			int Tu = int(TcScale * TexWidth * Wx);
			int Tv = int(TcScale * TexHeight * Wz);
			int TuGrad = int(TcScale * TexWidth * WxGrad);
			int TvGrad = int(TcScale * TexHeight * WzGrad);

			// Render a horizontal floor/ceiling span
			for (int Sx = SxMin; Sx < SxMax; Sx++)
			{
				int32 ColumnSpan = pColumnSpan[Sx];

				if (Sy < (ColumnSpan & 0xFFFF) && Sy >= (ColumnSpan >> 16))
				{
#ifdef DEBUG_PLANE_RENDERING
					*pScreen = Color;
#else
					uint8 Texel = pTexel[((Tv>>TvShift)&TvMask) + ((Tu>>16)&TuMask)];
					*pScreen = pPalette[pColorMap[Texel]];
#endif
				}

				Tu += TuGrad;
				Tv += TvGrad;
				pScreen++;
			}

			pScreen += Stride;
		}
	}
}

// ----------------------------------------------------------------
// Function:	RenderWall
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::RenderWall(DWallType WallType, const vec2& Wp0, const vec2& Wp1, fp32 WyTop, fp32 WyBottom, fp32 Tu0, fp32 Tu1, DTexture* pTexture, DTexture* pFloorTexture, DTexture* pCeilingTexture, uint8 LightLevel)
{
	// Convensions:
	//	Wx = World-space coordinate
	//	Vz = View-space	coordinate
	//	Px = Projected coordinate
	//	Sx = Screen-space coordinate (integral pixel value)
	//  Tx = Texture coordinate

	// Segment vertices in view-space
	vec2 Vp0 = m_pView->Transform(Wp0);
	vec2 Vp1 = m_pView->Transform(Wp1);

	// Ignore segment if completely behind clipping plane
	if (Vp0.y < NEARCLIP && Vp1.y < NEARCLIP)
		return;

	// Perform Z-clipping if necessary
	if (Vp0.y < NEARCLIP)
	{
		vec2 d = Vp1 - Vp0;

		// Interpolate texture coordinate
		Tu0 = Tu0 + (Tu1 - Tu0) * (NEARCLIP - Vp0.y) / (Vp1.y - Vp0.y);

		// Vp0 now lies on the clipping plane
		Vp0.x += (NEARCLIP - Vp0.y) * d.x / d.y;
		Vp0.y = NEARCLIP;
	}
	else if (Vp1.y < NEARCLIP)
	{
		vec2 d = Vp1 - Vp0;

		// Interpolate texture coordinate
		Tu1 = Tu1 - (Tu1 - Tu0) * (NEARCLIP - Vp1.y) / (Vp0.y - Vp1.y);

		// Vp0 now lies on the clipping plane
		Vp1.x += (NEARCLIP - Vp1.y) * d.x / d.y;
		Vp1.y = NEARCLIP;
	}

	// Compute Z reciprocals
	fp32 Vz0Rcp = 1 / Vp0.y;
	fp32 Vz1Rcp = 1 / Vp1.y;

	// Project left and right sides
	fp32 PxLeft = VP_PROJCOEFF_X * Vp0.x * Vz0Rcp + 1;
	fp32 PxRight = VP_PROJCOEFF_X * Vp1.x * Vz1Rcp + 1;

	// Ignore if completely outside screen
	if (PxRight <= PxLeft || PxRight <= 0 || PxLeft >= 2)
		return;

	// Scale to screen coordinates
	PxLeft *= VP_WIDTH/2;
	PxRight *= VP_WIDTH/2;

	// Project top and bottom sides
	WyTop -= m_pView->GetPosition().z;
	WyBottom -= m_pView->GetPosition().z;

	fp32 PyTopLeft = 1 - VP_PROJCOEFF_Y * WyTop * Vz0Rcp;
	fp32 PyTopRight = 1 - VP_PROJCOEFF_Y * WyTop * Vz1Rcp;
	fp32 PyBottomLeft = 1 - VP_PROJCOEFF_Y * WyBottom * Vz0Rcp;
	fp32 PyBottomRight = 1 - VP_PROJCOEFF_Y * WyBottom * Vz1Rcp;

	// Ignore if outside screen
	if (PyTopLeft >= PyBottomLeft || PyTopLeft >= 2 && PyTopRight >= 2 || PyBottomLeft <= 0 && PyBottomRight <= 0)
		return;

	// Scale to screen coordinates
	PyTopLeft *= VP_HEIGHT/2;
	PyTopRight *= VP_HEIGHT/2;
	PyBottomLeft *= VP_HEIGHT/2;
	PyBottomRight *= VP_HEIGHT/2;

	// Apply fake look up/down
	fp32 Shearing = m_pView->GetShearing();
	PyTopLeft -= Shearing;
	PyTopRight -= Shearing;
	PyBottomLeft -= Shearing;
	PyBottomRight -= Shearing;

	// Divide u-coordinates by Z for perspective-correct interpolating
	Tu0 *= Vz0Rcp;
	Tu1 *= Vz1Rcp;

	// Compute interpolators
	fp32 WidthRcp = 1 / (PxRight - PxLeft);

	fp32 YTop = PyTopLeft;
	fp32 YBottom = PyBottomLeft;
	fp32 YTopGrad = (PyTopRight - PyTopLeft) * WidthRcp;
	fp32 YBottomGrad = (PyBottomRight - PyBottomLeft) * WidthRcp;

	fp32 ZRcp = Vz0Rcp;
	fp32 ZRcpGrad = (Vz1Rcp - Vz0Rcp) * WidthRcp;

	fp32 TexU = Tu0;
	fp32 TexUGrad = (Tu1 - Tu0) * WidthRcp;
	fp32 TexVTop = 0.0f;
	fp32 TexVBottom = WyTop - WyBottom;

	// Snap to integer corrdinates and prestep interpolators
	fp32 XPrestep = -PxLeft;
	PxLeft = ceil(PxLeft);
	PxRight = ceil(PxRight)-1;
	XPrestep += PxLeft;

	ZRcp += XPrestep * ZRcpGrad;
	TexU += XPrestep * TexUGrad;
	YTop += XPrestep * YTopGrad;
	YBottom += XPrestep * YBottomGrad;

	// Clip to left and right side of screen
	if (PxLeft < 0)
	{
		ZRcp -= PxLeft * ZRcpGrad;
		TexU -= PxLeft * TexUGrad;
		YTop -= PxLeft * YTopGrad;
		YBottom -= PxLeft * YBottomGrad;
		PxLeft = 0;
	}
	if (PxRight > VP_WIDTH - 1)
		PxRight = VP_WIDTH - 1;

	int SxLeft = int(PxLeft);
	int SxRight = int(PxRight);

	// Do some fake lighting
	//int WallLightLevel = Wp1.x-Wp0.x < Wp1.y-Wp0.y ? FMin(31, LightLevel+4) : LightLevel;

	for (int Sx = SxLeft; Sx <= SxRight; Sx++)
	{
		int& rClipUpper = m_Clip[Sx].m_Upper;
		int& rClipLower = m_Clip[Sx].m_Lower;

		if (rClipUpper < rClipLower)
		{
			int SyTop = int(ceil(YTop));
			int SyBottom = int(ceil(YBottom)) - 1;

			// Render wall column
#if 0
			if (pTexture)
				RenderColumn(WallLightLevel, Sx, SyTop, SyBottom, TexU / ZRcp, TexVTop, TexVBottom, pTexture);
#else
			if (pTexture && SyTop < SyBottom && SyTop < rClipLower && SyBottom > rClipUpper)
			{
				int TexWidth = pTexture->m_Width;
				int TexHeight = pTexture->m_Height;
				int WidthRepeatBitmask = TexWidth-1;
				int HeightRepeatBitmask = TexHeight-1;

				int TexU2 = int(TexU / ZRcp) & WidthRepeatBitmask;
				fp32 TexV = TexVTop;
				fp32 TexVGrad = (TexVBottom - TexVTop) / (YBottom - YTop);

				fp32 YPrestep = fp32(SyTop) - YTop;
				TexV += TexVGrad*YPrestep;

				if (SyTop < rClipUpper)
				{
					TexV += (rClipUpper - SyTop) * TexVGrad; 
					SyTop = rClipUpper;
				}
				if (SyBottom > rClipLower)
					SyBottom = rClipLower;

				uint8 const* F_RESTRICT pTexel = pTexture->m_pData + TexHeight*TexU2;
				uint8 const* F_RESTRICT pColorMap = m_pColorMap->m_Data[LightLevel];
				uint32 const* F_RESTRICT pPalette = (const uint32*)m_pPalette->m_Data;
				uint32* F_RESTRICT pScreen = (uint32*)(m_Framebuffer.m_pPixels + SyTop*VP_WIDTH + Sx);

				for (int i = SyBottom - SyTop; i--;)
				{
					uint8 Texel = pTexel[int(TexV)&HeightRepeatBitmask];
					*pScreen = pPalette[pColorMap[Texel]];

					pScreen += VP_WIDTH;
					TexV += TexVGrad;
				}
			}
#endif
			// Ceiling
			if (WallType == WALLTYPE_UPPER || WallType == WALLTYPE_MIDDLE)
			{
				int CeilingTopPixel = rClipUpper;
				int CeilingBottomPixel = FClamp(SyTop, 0, rClipLower);

				if (CeilingTopPixel < CeilingBottomPixel)
					AddPlaneColumn(Sx, CeilingTopPixel, CeilingBottomPixel, WyTop, pCeilingTexture, LightLevel);

				rClipUpper = FClamp(SyBottom, rClipUpper, VP_HEIGHT);
			}

			// Floor
			if (WallType == WALLTYPE_LOWER || WallType == WALLTYPE_MIDDLE)
			{
				int FloorTopPixel = FClamp(SyBottom, rClipUpper, VP_HEIGHT);
				int FloorBottomPixel = rClipLower;

				if (FloorTopPixel < FloorBottomPixel)
					AddPlaneColumn(Sx, FloorTopPixel, FloorBottomPixel, WyBottom, pFloorTexture, LightLevel);

				rClipLower = FClamp(SyTop, 0, rClipLower);
			}

			if (rClipUpper >= rClipLower)
				m_ColumnsDone++;
		}

		ZRcp += ZRcpGrad;
		TexU += TexUGrad;
		YTop += YTopGrad;
		YBottom += YBottomGrad;
	}
}

// ----------------------------------------------------------------
// Function:	RenderColumn
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::RenderColumn(uint8 LightLevel, int x, int y0, int y1, fp32 u, fp32 v0, fp32 v1, DTexture* pTexture)
{
	int ClipUpper = m_Clip[x].m_Upper;
	int ClipLower = m_Clip[x].m_Lower;

	if (y0 >= y1 || y0 >= ClipLower || y1 <= ClipUpper)
		return;

	const int FixBits = 24;
	const int FixOne = 1 << FixBits;

	int TexWidth = pTexture->m_Width;
	int TexHeight = pTexture->m_Height;
	int WidthRepeatBitmask = TexWidth-1;
	int HeightRepeatBitmask = TexHeight-1;

	int TexU = int(u) & WidthRepeatBitmask;
	int TexV = int(FixOne * v0);
	int TexVGrad = int(FixOne * (v1 - v0) / (y1 - y0));

	if (y0 < ClipUpper)
	{
		TexV = (ClipUpper - y0) * TexVGrad; 
		y0 = ClipUpper;
	}
	if (y1 > ClipLower)
		y1 = ClipLower;

	uint8 const* F_RESTRICT pTexel = pTexture->m_pData + TexHeight*TexU;
	uint8 const* F_RESTRICT pColorMap = m_pColorMap->m_Data[LightLevel];
	uint32 const* F_RESTRICT pPalette = (const uint32*)m_pPalette->m_Data;
	uint32* F_RESTRICT pScreen = (uint32*)(m_Framebuffer.m_pPixels + y0*VP_WIDTH + x);

	for (int i = y1 - y0; i--;)
	{
		uint8 Texel = pTexel[(TexV>>FixBits)&HeightRepeatBitmask];
		*pScreen = pPalette[pColorMap[Texel]];

		pScreen += VP_WIDTH;
		TexV += TexVGrad;
	}
}

// ----------------------------------------------------------------
// Function:	DebugLine
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::DebugLine(const vec3& Wp0, const vec3& Wp1, uint32 Color)
{
	vec3 Vp0 = m_pView->Transform(Wp0);
	vec3 Vp1 = m_pView->Transform(Wp1);

	if (Vp0.z < NEARCLIP || Vp1.z < NEARCLIP)
		return;

	fp32 Px0 = 1 + VP_PROJCOEFF_X * Vp0.x / Vp0.z;
	fp32 Py0 = 1 - VP_PROJCOEFF_Y * Vp0.y / Vp0.z;

	fp32 Px1 = 1 + VP_PROJCOEFF_X * Vp1.x / Vp1.z;
	fp32 Py1 = 1 - VP_PROJCOEFF_Y * Vp1.y / Vp1.z;

	int Sx0 = int(Px0 * (VP_WIDTH/2));
	int Sy0 = int(Py0 * (VP_HEIGHT/2));

	int Sx1 = int(Px1 * (VP_WIDTH/2));
	int Sy1 = int(Py1 * (VP_HEIGHT/2));

	RasterizeLine(Sx0, Sy0, Sx1, Sy1, Color);
}

// ----------------------------------------------------------------
// Function:	DebugVector
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::DebugVector(const vec3& Wp0, const vec3& Wp1, uint32 Color)
{
	vec3 v = Wp1 - Wp0;
	vec3 n0;
	vec3 n1;

	FVectorMath::GetOrthonormalBasis(v, n0, n1);

	n0 *= v.GetLength();

	DebugLine(Wp0, Wp1, Color);
	DebugLine(Wp1, Wp1 + 0.1f * ( n0 - v), Color);
	DebugLine(Wp1, Wp1 + 0.1f * (-n0 - v), Color);
	DebugLine(Wp1, Wp1 + 0.1f * ( n1 - v), Color);
	DebugLine(Wp1, Wp1 + 0.1f * (-n1 - v), Color);
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::Clear()
{
	FMemory::Fill(m_Framebuffer.m_pPixels, m_Framebuffer.m_Width * m_Framebuffer.m_Height * 4, 0);
}

// ----------------------------------------------------------------
// Function:	RasterizeLine
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::RasterizePixelSafe(int x, int y, uint32 Color)
{
	if (x >= 0 && y >= 0 && x < m_Framebuffer.m_Width && y < m_Framebuffer.m_Height)
		m_Framebuffer.m_pPixels[y * m_Framebuffer.m_Width + x] = Color;
}

// ----------------------------------------------------------------
// Function:	RasterizeLine
// Description: N/A
// ----------------------------------------------------------------
void DRenderContext::RasterizeLine(int startx, int starty, int endx, int endy, uint32 color)
{
	int t, distance;
	int xerr = 0, yerr = 0, delta_x, delta_y;
	int incx, incy;

	/* compute the distances in both directions */
	delta_x = endx - startx;
	delta_y = endy - starty;

	/* Compute the direction of the increment,
	an increment of 0 means either a horizontal or vertical
	line.
	*/
	if (delta_x > 0) incx = 1;
	else if (delta_x == 0) incx = 0;
	else incx = -1;

	if (delta_y > 0) incy = 1;
	else if (delta_y == 0) incy = 0;
	else incy = -1;

	/* determine which distance is greater */
	delta_x = FMath::Abs(delta_x);
	delta_y = FMath::Abs(delta_y);
	if (delta_x > delta_y) distance = delta_x;
	else distance = delta_y;

	/* draw the line */
	for (t = 0; t <= distance + 1; t++) {
		RasterizePixelSafe(startx, starty, color);

		xerr += delta_x;
		yerr += delta_y;
		if (xerr > distance) {
			xerr -= distance;
			startx += incx;
		}
		if (yerr > distance) {
			yerr -= distance;
			starty += incy;
		}
	}
}
