// ----------------------------------------------------------------
// File: bitmaptexture.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/math/math.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/raster/bitmaptools.h>

// ----------------------------------------------------------------
// Class:		FBitmapTexture
// Description:	CPU-side mipmapped bitmap texture
// ----------------------------------------------------------------
class FBitmapTexture
{
public:
	// Build from source bitmap
	void Build(const FBitmap&);

	// Sample bilinear at the given mip level, wrapping instead of clamping to edge if bRepeat
	F_INLINE vec3 SampleBilinear(float32 u, float32 v, int iMip, bool bRepeat) const;
	// Sample bilinear with exact linear color decode, wrapping instead of clamping to edge if bRepeat
	F_INLINE vec3 SampleBilinearLinear(float32 u, float32 v, int iMip, bool bRepeat) const;
	// Sample bilinear with approximate linear color decode, wrapping instead of clamping to edge if bRepeat
	F_INLINE vec3 SampleBilinearLinearApprox(float32 u, float32 v, int iMip, bool bRepeat) const;

	// Returns the number of mip levels, including the base level
	F_INLINE int GetNumMips() const { return m_Mips.GetNum(); }
	// Returns the first mip level whose longest edge is no larger than TargetResolution
	F_INLINE int GetAreaAverageMipLevel(int TargetResolution = 8) const;
	// Returns the mip level whose texel size best matches a sample footprint in normalized UV units
	F_INLINE int GetMipLevelForFootprint(float32 FootprintU, float32 FootprintV) const;
	// Returns the mip level whose texel size best matches two projected sample axes in normalized UV units
	F_INLINE int GetMipLevelForFootprint(const vec2& FootprintU, const vec2& FootprintV) const;

	friend FReader& operator >> (FReader&, FBitmapTexture&);
	friend FWriter& operator << (FWriter&, const FBitmapTexture&);

private:
	// Generate the mip chain from m_Mips[0] down to 1x1
	void GenerateMips();

	FArray<FBitmap> m_Mips;
};

// ----------------------------------------------------------------
// Function:	SampleBilinear
// Description:	Bilinear sample, clamped or wrapped to repeat at the edge
// ----------------------------------------------------------------
F_INLINE vec3 FBitmapTexture::SampleBilinear(float32 u, float32 v, int iMip, bool bRepeat) const
{
	return FBitmapTools::SampleBilinear(m_Mips[iMip], u, v, bRepeat);
}

// ----------------------------------------------------------------
// Function:	SampleBilinearLinear
// Description:	Bilinear sample with exact linear color decode
// ----------------------------------------------------------------
F_INLINE vec3 FBitmapTexture::SampleBilinearLinear(float32 u, float32 v, int iMip, bool bRepeat) const
{
	return FBitmapTools::SampleBilinearLinear(m_Mips[iMip], u, v, bRepeat);
}

// ----------------------------------------------------------------
// Function:	SampleBilinearLinearApprox
// Description:	Bilinear sample with approximate linear color decode
// ----------------------------------------------------------------
F_INLINE vec3 FBitmapTexture::SampleBilinearLinearApprox(float32 u, float32 v, int iMip, bool bRepeat) const
{
	return FBitmapTools::SampleBilinearLinearApprox(m_Mips[iMip], u, v, bRepeat);
}

// ----------------------------------------------------------------
// Function:	GetAreaAverageMipLevel
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE int FBitmapTexture::GetAreaAverageMipLevel(int TargetResolution) const
{
	const int NumMips = m_Mips.GetNum();

	for (int iMip = 0; iMip < NumMips - 1; iMip++)
	{
		if (FMax(m_Mips[iMip].GetWidth(), m_Mips[iMip].GetHeight()) <= TargetResolution)
			return iMip;
	}

	return NumMips - 1;
}

// ----------------------------------------------------------------
// Function:	GetMipLevelForFootprint
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE int FBitmapTexture::GetMipLevelForFootprint(float32 FootprintU, float32 FootprintV) const
{
	return GetMipLevelForFootprint(vec2(FootprintU, 0.0f), vec2(0.0f, FootprintV));
}

// ----------------------------------------------------------------
// Function:	GetMipLevelForFootprint
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE int FBitmapTexture::GetMipLevelForFootprint(const vec2& FootprintU, const vec2& FootprintV) const
{
	const float32 Width = float32(m_Mips[0].GetWidth());
	const float32 Height = float32(m_Mips[0].GetHeight());
	const vec2 TexelsU(FootprintU.x * Width, FootprintU.y * Height);
	const vec2 TexelsV(FootprintV.x * Width, FootprintV.y * Height);
	const float32 Texels = FMax(vec2::Length(TexelsU), vec2::Length(TexelsV));

	if (Texels <= 1.0f)
		return 0;

	return FClamp(FMath::RoundToInt32(FMath::Log2(Texels)), 0, m_Mips.GetNum() - 1);
}
