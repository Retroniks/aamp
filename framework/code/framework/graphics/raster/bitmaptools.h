// ----------------------------------------------------------------
// File: bitmaptools.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/math/math.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include "bitmap.h"

// ----------------------------------------------------------------
// Namespace:	FBitmapTools
// Description:	Processing algorithms that operate on FBitmap data
// ----------------------------------------------------------------
namespace FBitmapTools
{
	// ----------------------------------------------------------------
	// Class:		LFilter
	// Description:	3x3 kernel filter
	// ----------------------------------------------------------------
	class LFilter
	{
	public:
		LFilter();
		~LFilter() { }

		float32* operator [] (int32 y) { return m_pKernel[y]; }
		const float32* operator [] (int32 y) const { return m_pKernel[y]; }

		void SetScale(float32 Scale) { m_Scale = Scale; }
		void SetOffset(float32 Offset) { m_Offset = Offset; }
		void SetRepeat(bool bRepeat) { m_bRepeat = bRepeat; }

		float32 GetScale() const { return m_Scale; }
		float32 GetOffset() const { return m_Offset; }
		bool IsRepeat() const { return m_bRepeat; }

	private:
		bool m_bRepeat;
		float32 m_Scale; // Sum / Scale
		float32 m_Offset;
		float32 m_pKernel[3][3]; // YxX
	};

	// ----------------------------------------------------------------
	// Class:		LColorLookupTable
	// Description:	Normalized sRGB 3D lookup table
	// ----------------------------------------------------------------
	class LColorLookupTable
	{
	public:
		// Reads a normalized 3D .cube lookup table
		bool Read(FReader& rReader);
		// Returns true if a table is loaded
		F_INLINE bool IsValid() const { return !m_Colors.IsEmpty(); }
		// Samples a normalized sRGB color from the loaded table
		v128 Sample(v128 Color) const;

	private:
		FArray<v128> m_Colors;
		int m_Size = 0;
	};

	// Mipmap generation filter, used by GenerateMipmap
	enum class LMipFilter
	{
		BOX,			// Exact non-overlapping block average, cheapest
		TRIANGLE,		// Tent filter, wider support radius, smoother falloff
		KAISER,			// Windowed-sinc filter, sharper with less ringing than a plain sinc
	};

	// Generate mip levels 1 through 1x1 using the source bitmap's color-space format
	bool GenerateMipmapChain(const FBitmap& Src, FArray<FBitmap>& rMips, LMipFilter Filter);
	// Generate normal map
	void GenerateNormalMap(const FBitmap& Src, FBitmap& rDest, float32 Slope = 255.0f);
	// Add an outer outline around non-transparent pixels in an RGBA8 sRGB bitmap
	void AddAlphaOutline(FBitmap& rBitmap, const FColor32& Color, int Thickness);
	// Add an outer outline around non-transparent pixels in an RGBA8 linear bitmap
	void AddAlphaOutline(FBitmap& rBitmap, const FColor32Linear& Color, int Thickness);

	// Apply 3x3 kernel filter and write result to another bitmap
	void ApplyFilter(const FBitmap& Src, const LFilter& Filter, FBitmap& rDest);
	// Apply 3x3 kernel filter
	void ApplyFilter(FBitmap& rBitmap, const LFilter& Filter);

	// Applies a lookup table to RGB8 or RGBA8 sRGB pixels and preserves alpha
	void ApplyColorTransform(FBitmap& rBitmap, const LColorLookupTable& Table);
	// Adjusts sRGB pixels with hue in degrees, a saturation multiplier and a 0-255 RGBA tint
	void ApplyColorTransform(FBitmap& rBitmap, float32 HueDegrees, float32 Saturation, const vec4& Tint);

	// Sample bilinear, wrapping instead of clamping to edge if bRepeat
	F_INLINE vec3 SampleBilinear(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat);
	// Sample bilinear in exact linear color space, wrapping instead of clamping to edge if bRepeat
	F_INLINE vec3 SampleBilinearLinear(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat);
	// Sample bilinear using an approximate sRGB decode, wrapping instead of clamping to edge if bRepeat
	F_INLINE vec3 SampleBilinearLinearApprox(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat);
}

namespace FBitmapTools::Impl
{
	// ----------------------------------------------------------------
	// Struct:		PixelSampleContext
	// Description:	Bitmap state used by a bilinear sample
	// ----------------------------------------------------------------
	struct PixelSampleContext
	{
		const uint8* pData;
		int Pitch;
		int BytesPerPixel;
		FBitmap::LFormat Format;
	};

	// ----------------------------------------------------------------
	// Struct:		SampleBilinearCoords
	// Description:	Bilinear sample coordinates and interpolation weights
	// ----------------------------------------------------------------
	struct SampleBilinearCoords
	{
		int x0;
		int x1;
		int y0;
		int y1;
		float32 fx;
		float32 fy;
	};

	// ----------------------------------------------------------------
	// Function:	LoadFloatBits
	// Description:	Loads native float bits without aliasing through float32*
	// ----------------------------------------------------------------
	F_INLINE uint32 LoadFloatBits(const uint8* pData)
	{
#if defined F_CPU_ENDIAN_LITTLE
		return uint32(pData[0]) | (uint32(pData[1]) << 8) | (uint32(pData[2]) << 16) | (uint32(pData[3]) << 24);
#elif defined F_CPU_ENDIAN_BIG
		return (uint32(pData[0]) << 24) | (uint32(pData[1]) << 16) | (uint32(pData[2]) << 8) | uint32(pData[3]);
#else
#	error "CPU endian not defined"
#endif
	}

	// ----------------------------------------------------------------
	// Function:	LoadFloat
	// Description:	Loads an untyped float component without aliasing through float32*
	// ----------------------------------------------------------------
	F_INLINE float32 LoadFloat(const uint8* pData)
	{
		return std::bit_cast<float32>(LoadFloatBits(pData));
	}

	// ----------------------------------------------------------------
	// Function:	ToVec3
	// Description:	Converts SIMD lanes to RGB vector
	// ----------------------------------------------------------------
	F_INLINE vec3 ToVec3(const v128 Color)
	{
		return vec3(v128::Extract<0>(Color), v128::Extract<1>(Color), v128::Extract<2>(Color));
	}

	// ----------------------------------------------------------------
	// Function:	LerpV128
	// Description:	Interpolates SIMD lanes
	// ----------------------------------------------------------------
	F_INLINE v128 LerpV128(const v128 a, const v128 b, float32 t)
	{
		return v128::MulAdd(v128::Sub(b, a), v128::Scalar(t), a);
	}

	// ----------------------------------------------------------------
	// Function:	DecodeLinearApprox
	// Description:	Applies the fast square approximation to encoded sRGB lanes
	// ----------------------------------------------------------------
	F_INLINE v128 DecodeLinearApprox(const v128 Color)
	{
		return v128::Mul(Color, Color);
	}

	// ----------------------------------------------------------------
	// Function:	WrapPosition
	// Description:	Wraps one texel step outside the valid range
	// ----------------------------------------------------------------
	F_INLINE int WrapPosition(int Position, int Size)
	{
		if (Position >= Size)
			return Position - Size;
		if (Position < 0)
			return Position + Size;

		return Position;
	}

	// ----------------------------------------------------------------
	// Function:	GetPixelPtr
	// Description:	Returns the byte address of a pixel
	// ----------------------------------------------------------------
	F_INLINE const uint8* GetPixelPtr(const PixelSampleContext& Context, int x, int y)
	{
		return Context.pData + y * Context.Pitch + x * Context.BytesPerPixel;
	}

	// ----------------------------------------------------------------
	// Function:	LoadPixel
	// Description:	Loads a bitmap pixel into normalized SIMD lanes
	// ----------------------------------------------------------------
	template <bool bLinear, bool bApprox, FBitmap::LFormat Format>
	F_INLINE v128 LoadPixel(const PixelSampleContext& Context, int x, int y)
	{
		const uint8* pPixel = GetPixelPtr(Context, x, y);
		v128 Color;

		if constexpr (Format == FBitmap::FMT_R8_LINEAR)
		{
			Color = v128::Scalar(float32(pPixel[0]) * (1.0f / 255.0f));
		}
		else if constexpr (Format == FBitmap::FMT_RGB8_LINEAR)
		{
			Color = v128::Mul(v128::Load(float32(pPixel[0]), float32(pPixel[1]), float32(pPixel[2]), 255.0f), v128::Scalar(1.0f / 255.0f));
		}
		else if constexpr (Format == FBitmap::FMT_RGBA8_LINEAR)
		{
			Color = v128::Mul(v128::Load_u8_f32(pPixel), v128::Scalar(1.0f / 255.0f));
		}
		else if constexpr (Format == FBitmap::FMT_RGB8_SRGB || Format == FBitmap::FMT_RGBA8_SRGB)
		{
			if constexpr (bLinear && !bApprox)
			{
				const uint8 Alpha = Format == FBitmap::FMT_RGBA8_SRGB ? pPixel[3] : uint8(255);
				const FColor128Linear Linear = FColorTransfer::ToLinear(FColor32(pPixel[0], pPixel[1], pPixel[2], Alpha));
				Color = v128::Load(Linear.m_R, Linear.m_G, Linear.m_B, Linear.m_A);
			}
			else if constexpr (Format == FBitmap::FMT_RGB8_SRGB)
			{
				Color = v128::Mul(v128::Load(float32(pPixel[0]), float32(pPixel[1]), float32(pPixel[2]), 255.0f), v128::Scalar(1.0f / 255.0f));
			}
			else
			{
				Color = v128::Mul(v128::Load_u8_f32(pPixel), v128::Scalar(1.0f / 255.0f));
			}

			if constexpr (bLinear && bApprox)
				Color = DecodeLinearApprox(Color);
		}
		else if constexpr (Format == FBitmap::FMT_R32F_LINEAR)
		{
			Color = v128::Scalar(LoadFloat(pPixel));
		}
		else if constexpr (Format == FBitmap::FMT_RGB32F_LINEAR)
		{
			Color = v128::Load(LoadFloat(pPixel), LoadFloat(pPixel + sizeof(float32)), LoadFloat(pPixel + 2 * sizeof(float32)), 1.0f);
		}
		else if constexpr (Format == FBitmap::FMT_RGBA32F_LINEAR)
		{
			Color = v128::Load(LoadFloat(pPixel), LoadFloat(pPixel + sizeof(float32)), LoadFloat(pPixel + 2 * sizeof(float32)), LoadFloat(pPixel + 3 * sizeof(float32)));
		}
		else
		{
			F_ERROR_NOTIMPLEMENTED;
			Color = v128::Zero();
		}

		return Color;
	}

	// ----------------------------------------------------------------
	// Function:	LoadFallbackPixel
	// Description:	Loads a bitmap pixel through generic FBitmap access
	// ----------------------------------------------------------------
	template <bool bLinear, bool bApprox>
	F_INLINE v128 LoadFallbackPixel(const FBitmap& Bitmap, int x, int y)
	{
		const bool bSRGB = FBitmap::IsSRGBFormat(Bitmap.GetFormat());
		v128 Color;
		if (bSRGB)
		{
			const FColor32 Pixel = Bitmap.GetPixel(x, y);
			if constexpr (bLinear && !bApprox)
			{
				const FColor128Linear Linear = FColorTransfer::ToLinear(Pixel);
				Color = v128::Load(Linear.m_R, Linear.m_G, Linear.m_B, Linear.m_A);
			}
			else
			{
				Color = v128::Mul(v128::Load(float32(Pixel.GetRedI8()), float32(Pixel.GetGreenI8()), float32(Pixel.GetBlueI8()), float32(Pixel.GetAlphaI8())), v128::Scalar(1.0f / 255.0f));
			}
		}
		else
		{
			const FColor128Linear Pixel = Bitmap.GetPixel<FColor128Linear>(x, y);
			Color = v128::Load(Pixel.GetRedF32(), Pixel.GetGreenF32(), Pixel.GetBlueF32(), Pixel.GetAlphaF32());
		}
		if constexpr (bLinear && bApprox)
		{
			if (bSRGB)
				Color = DecodeLinearApprox(Color);
		}

		return Color;
	}

	// ----------------------------------------------------------------
	// Function:	CalculateSampleBilinearCoords
	// Description:	Calculates bilinear sample coordinates
	// ----------------------------------------------------------------
	F_INLINE bool CalculateSampleBilinearCoords(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat, SampleBilinearCoords& rCoords)
	{
		const int Width = Bitmap.GetWidth();
		const int Height = Bitmap.GetHeight();

		if (Width <= 0 || Height <= 0)
			return false;

		if (bRepeat)
		{
			u -= FMath::Floor(u);
			v -= FMath::Floor(v);
		}

		const float32 x = u * Width - 0.5f;
		const float32 y = v * Height - 0.5f;
		const int FloorX = int(FMath::Floor(x));
		const int FloorY = int(FMath::Floor(y));
		rCoords.fx = FClamp(x - float32(FloorX), 0.0f, 1.0f);
		rCoords.fy = FClamp(y - float32(FloorY), 0.0f, 1.0f);

		if (bRepeat)
		{
			rCoords.x0 = WrapPosition(FloorX, Width);
			rCoords.x1 = WrapPosition(FloorX + 1, Width);
			rCoords.y0 = WrapPosition(FloorY, Height);
			rCoords.y1 = WrapPosition(FloorY + 1, Height);
		}
		else
		{
			rCoords.x0 = FClamp(FloorX, 0, Width - 1);
			rCoords.x1 = FClamp(FloorX + 1, 0, Width - 1);
			rCoords.y0 = FClamp(FloorY, 0, Height - 1);
			rCoords.y1 = FClamp(FloorY + 1, 0, Height - 1);
		}

		return true;
	}

	// ----------------------------------------------------------------
	// Function:	Interpolate
	// Description:	Interpolates four samples using bilinear weights
	// ----------------------------------------------------------------
	F_INLINE vec3 Interpolate(const SampleBilinearCoords& Coords, v128 c00, v128 c10, v128 c01, v128 c11)
	{
		const v128 c0 = LerpV128(c00, c10, Coords.fx);
		const v128 c1 = LerpV128(c01, c11, Coords.fx);

		return ToVec3(LerpV128(c0, c1, Coords.fy));
	}

	// ----------------------------------------------------------------
	// Function:	SampleBilinearFormat
	// Description:	Samples one selected bitmap format
	// ----------------------------------------------------------------
	template <bool bLinear, bool bApprox, FBitmap::LFormat Format>
	F_INLINE vec3 SampleBilinearFormat(const PixelSampleContext& Context, const SampleBilinearCoords& Coords)
	{
		const v128 c00 = LoadPixel<bLinear, bApprox, Format>(Context, Coords.x0, Coords.y0);
		const v128 c10 = LoadPixel<bLinear, bApprox, Format>(Context, Coords.x1, Coords.y0);
		const v128 c01 = LoadPixel<bLinear, bApprox, Format>(Context, Coords.x0, Coords.y1);
		const v128 c11 = LoadPixel<bLinear, bApprox, Format>(Context, Coords.x1, Coords.y1);

		return Interpolate(Coords, c00, c10, c01, c11);
	}

	// ----------------------------------------------------------------
	// Function:	SampleBilinearFallback
	// Description:	Samples through generic FBitmap access
	// ----------------------------------------------------------------
	template <bool bLinear, bool bApprox>
	F_INLINE vec3 SampleBilinearFallback(const FBitmap& Bitmap, const SampleBilinearCoords& Coords)
	{
		const v128 c00 = LoadFallbackPixel<bLinear, bApprox>(Bitmap, Coords.x0, Coords.y0);
		const v128 c10 = LoadFallbackPixel<bLinear, bApprox>(Bitmap, Coords.x1, Coords.y0);
		const v128 c01 = LoadFallbackPixel<bLinear, bApprox>(Bitmap, Coords.x0, Coords.y1);
		const v128 c11 = LoadFallbackPixel<bLinear, bApprox>(Bitmap, Coords.x1, Coords.y1);

		return Interpolate(Coords, c00, c10, c01, c11);
	}

	// ----------------------------------------------------------------
	// Function:	SampleBilinearImpl
	// Description:	Samples raw or exact linear bitmap color
	// ----------------------------------------------------------------
	template <bool bLinear, bool bApprox>
	F_INLINE vec3 SampleBilinearImpl(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat)
	{
		SampleBilinearCoords Coords;
		if (!CalculateSampleBilinearCoords(Bitmap, u, v, bRepeat, Coords))
			return vec3(0.0f);

		const PixelSampleContext Context =
		{
			reinterpret_cast<const uint8*>(Bitmap.GetDataPtr()),
			Bitmap.GetPitch(),
			Bitmap.GetBytesPerPixel(),
			Bitmap.GetFormat(),
		};

		switch (Context.Format)
		{
			case FBitmap::FMT_R8_LINEAR:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_R8_LINEAR>(Context, Coords);

			case FBitmap::FMT_RGB8_LINEAR:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_RGB8_LINEAR>(Context, Coords);

			case FBitmap::FMT_RGBA8_LINEAR:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_RGBA8_LINEAR>(Context, Coords);

			case FBitmap::FMT_RGB8_SRGB:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_RGB8_SRGB>(Context, Coords);

			case FBitmap::FMT_RGBA8_SRGB:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_RGBA8_SRGB>(Context, Coords);

			case FBitmap::FMT_R32F_LINEAR:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_R32F_LINEAR>(Context, Coords);

			case FBitmap::FMT_RGB32F_LINEAR:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_RGB32F_LINEAR>(Context, Coords);

			case FBitmap::FMT_RGBA32F_LINEAR:
				return SampleBilinearFormat<bLinear, bApprox, FBitmap::FMT_RGBA32F_LINEAR>(Context, Coords);

			default:
				return SampleBilinearFallback<bLinear, bApprox>(Bitmap, Coords);
		}
	}
}

namespace FBitmapTools
{
	// ----------------------------------------------------------------
	// Function:	SampleBilinear
	// Description:	Samples raw bitmap color
	// ----------------------------------------------------------------
	F_INLINE vec3 SampleBilinear(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat)
	{
		return Impl::SampleBilinearImpl<false, false>(Bitmap, u, v, bRepeat);
	}

	// ----------------------------------------------------------------
	// Function:	SampleBilinearLinear
	// Description:	Samples exact linear bitmap color
	// ----------------------------------------------------------------
	F_INLINE vec3 SampleBilinearLinear(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat)
	{
		return Impl::SampleBilinearImpl<true, false>(Bitmap, u, v, bRepeat);
	}

	// ----------------------------------------------------------------
	// Function:	SampleBilinearLinearApprox
	// Description:	Samples approximately decoded linear bitmap color
	// ----------------------------------------------------------------
	F_INLINE vec3 SampleBilinearLinearApprox(const FBitmap& Bitmap, float32 u, float32 v, bool bRepeat)
	{
		return Impl::SampleBilinearImpl<true, true>(Bitmap, u, v, bRepeat);
	}
}
