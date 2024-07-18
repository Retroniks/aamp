#ifndef ENGINE_RENDER_H
#define ENGINE_RENDER_H

#include <framework/base/container/array.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/math.h>
#include <framework/base/memory/allocator_linear.h>
#include <framework/base/types/color.h>
#include <framework/graphics/raster/bitmap.h>

const int VP_WIDTH			= 1280;
const int VP_HEIGHT			= 720;
const fp32 VP_VFOV			= FMath::DegToRad(90.0f);
const fp32 VP_ASPECTRATIO	= (fp32)VP_WIDTH / (fp32)VP_HEIGHT;
const fp32 VP_VIEWPLANEDIST	= FMath::Cot(VP_VFOV/2);
const fp32 VP_PROJCOEFF_X	= VP_VIEWPLANEDIST;
const fp32 VP_PROJCOEFF_Y	= VP_VIEWPLANEDIST*VP_ASPECTRATIO;

enum DWallType
{
	WALLTYPE_LOWER,
	WALLTYPE_UPPER,
	WALLTYPE_MIDDLE,
};

// ----------------------------------------------------------------
// Class:		DRenderView
// Description: N/A
// ----------------------------------------------------------------
class DRenderView
{
public:
	DRenderView()
	{
		SetAngle(0);
	}

	void SetPosition(const vec3& Position)
	{
		m_Position = Position;
	}

	void SetAngle(fp32 Angle)
	{
		m_Angle = Angle;
		m_AngleSin = FMath::Sin(m_Angle);
		m_AngleCos = FMath::Cos(m_Angle);
	}

	void SetShearing(fp32 Shearing)
	{
		m_Shearing = Shearing;
	}

	// Transform world-space to view-space
	vec2 Transform(const vec2& WorldPos) const
	{
		fp32 x = WorldPos.x - m_Position.x;
		fp32 y = WorldPos.y - m_Position.y;

		return vec2(m_AngleCos*x - y*m_AngleSin, m_AngleCos*y + x*m_AngleSin);
	}

	// Transform world-space to view-space
	vec3 Transform(const vec3& WorldPos) const
	{
		vec2 xz(WorldPos.x, WorldPos.z);
		xz = Transform(xz);
		return vec3(xz.x, WorldPos.y - m_Position.z, xz.y);
	}

	F_INLINE fp32 GetAngle() const { return m_Angle; }
	F_INLINE fp32 GetAngleSin() const { return m_AngleSin; }
	F_INLINE fp32 GetAngleCos() const { return m_AngleCos; }
	F_INLINE fp32 GetShearing() const { return m_Shearing; }
	F_INLINE vec2 GetPosition2D() const { return vec2(m_Position.x, m_Position.y); }
	F_INLINE const vec3& GetPosition() const { return m_Position; }

private:
	vec3 m_Position;
	fp32 m_AngleSin;
	fp32 m_AngleCos;
	fp32 m_Angle;
	fp32 m_Shearing;
};

// ----------------------------------------------------------------
// Struct:		DColorMap
// Description: N/A
// ----------------------------------------------------------------
struct DColorMap
{
	uint8 m_Data[32][256];
};

// ----------------------------------------------------------------
// Struct:		DFramebuffer
// Description: N/A
// ----------------------------------------------------------------
struct DFramebuffer
{
	uint32* m_pPixels = nullptr;
	int m_Width = 0;
	int m_Height = 0;
};

// ----------------------------------------------------------------
// Class:		DTexture
// Description: N/A
// ----------------------------------------------------------------
class DTexture
{
public:
	DTexture()
	{
		m_pData = 0x0;
	}

	~DTexture()
	{
		delete [] m_pData;
	}

	void Create(const FBitmap& Bitmap, bool bSky, bool bFlip)
	{
		m_bSky = bSky;
		m_Width = Bitmap.GetWidth();
		m_Height = Bitmap.GetHeight();
		m_WidthBit = FMath::Log2((uint32)m_Width);
		m_HeightBit = FMath::Log2((uint32)m_Height);
		m_pData = new uint8 [m_Width * m_Height];

		if (bFlip)
		{
			for (int y = 0; y < m_Height; y++)
			{
				for (int x = 0; x < m_Width; x++)
					m_pData[x*m_Height+y] = Bitmap.GetPixel8(x, y);
			}
		}
		else
		{
			for (int y = 0; y < m_Height; y++)
			{
				for (int x = 0; x < m_Width; x++)
					m_pData[y*m_Width+x] = Bitmap.GetPixel8(x, y);
			}
		}
	}

	int16 m_Width;
	int16 m_WidthBit;
	int16 m_Height;
	int16 m_HeightBit;
	uint8* m_pData;
	bool m_bSky;
};

// ----------------------------------------------------------------
// Class:		DRasterPlane
// Description: N/A
// ----------------------------------------------------------------
class DRasterPlane
{
public:
	DRasterPlane()
	{
		m_XMin = VP_WIDTH+1;
		m_XMax = -1;
		m_YMin = VP_HEIGHT+1;
		m_YMax = -1;

		// Initialize column spans to invalid
		for (int i = 0; i < VP_WIDTH; i++)
			m_ColumnSpan[i] = VP_HEIGHT << 16;
	}

	void ExpandColumnSpan(int iColumn, int YMin, int YMax)
	{
		F_ASSERT(YMin >= 0 && YMax >= YMin);

		YMin = FMin(m_ColumnSpan[iColumn] >> 16, YMin);
		YMax = FMax(m_ColumnSpan[iColumn] & 0xFFFF, YMax);

		m_ColumnSpan[iColumn] = (YMin << 16) | YMax;
	}

	F_INLINE void GetColumnSpan(int iColumn, int& rYMin, int& rYMax)
	{
		rYMin = m_ColumnSpan[iColumn] >> 16;
		rYMax = m_ColumnSpan[iColumn] & 0xFFFF;
	}

	int32 m_ColumnSpan[VP_WIDTH];	// min {inclusive), max (exclisive)
	int16 m_XMin;					// inclusive
	int16 m_XMax;					// exclusive
	int16 m_YMin;					// inclusive
	int16 m_YMax;					// exclusive

	fp32 m_Height;
	uint8 m_LightLevel;

	DTexture* m_pTexture;
};

// ----------------------------------------------------------------
// Class:		DRenderContext
// Description: N/A
// ----------------------------------------------------------------
class DRenderContext
{
	struct LClip
	{
		int32 m_Upper;
		int32 m_Lower;
	};

public:
	DRenderContext();
	~DRenderContext();

	void BeginFrame(const DFramebuffer&, const DRenderView*);
	void EndFrame();

	void SetPalette(const FPalette* pPalette) { m_pPalette = pPalette; }
	void SetColorMap(const DColorMap* pColorMap) { m_pColorMap = pColorMap; }

	void RenderWall(DWallType, const vec2& Wp0, const vec2& Wp1, fp32 WyTop, fp32 WyBottom, fp32 Tu0, fp32 Tu1, DTexture* pTexture, DTexture* pFloorTexture, DTexture* pCeilingTexture, uint8 LightLevel);
	void AddPlaneColumn(int x, int y0, int y1, fp32 Height, DTexture* pTexture, uint8 LightLevel);
	bool IsColumnsLeft() const { return m_ColumnsDone < VP_WIDTH; } 

	void DebugLine(const vec3& Wp0, const vec3& Wp1, uint32 Color);
	void DebugVector(const vec3& Wp0, const vec3& Wp1, uint32 Color);

	void Clear();
	void RasterizePixelSafe(int x, int y, uint32 Color);
	void RasterizeLine(int x0, int y0, int x1, int y1, uint32 Color);

	DRenderView const* GetView() const { return m_pView; }
	DFramebuffer const& GetFramebuffer() const { return m_Framebuffer; }

private:
	void RenderPlanes();
	void RenderColumn(uint8 LightLevel, int x, int y0, int y1, fp32 u, fp32 v0, fp32 v1, DTexture* pTexture);

public:
	uint16 m_Stat_SubsectorsRendered;
	uint16 m_Stat_NodesTraversed;

private:
	LClip m_Clip[VP_WIDTH];
	FPalette const* m_pPalette;
	DColorMap const* m_pColorMap;
	DRenderView const* m_pView;
	DFramebuffer m_Framebuffer;

	uint16 m_ColumnsDone;

	FMemoryAllocatorLinear m_Heap;
	FArray<DRasterPlane*> m_Planes;
};

#endif
