// ----------------------------------------------------------------
// File: rasterizer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/cpu/v128.h>

// ----------------------------------------------------------------
// Class:		FRasterizer
// Description:	Software rasterizer
// ----------------------------------------------------------------
class FRasterizer
{
public:
	FRasterizer() { }
	virtual ~FRasterizer() { }

	// Begin rasterization
	virtual void Begin(int Width, int Height, uint32* pPixels);
	// End rasterization
	virtual void End() { }

	// Clear to black
	void Clear();

	// Rasterize opaque pixel
	void Pixel(int x, int y, uint32 ColorSRGB) const;
	// Rasterize alpha-blended pixel
	void PixelBlended(int x, int y, uint32 ColorSRGB, float32 Alpha) const;
	void PixelBlended(int x, int y, v128 ColorLinear, float32 Alpha) const;
	// Rasterize sub-pixel with bilinear weights
	void PixelBilinear(float32 x, float32 y, uint32 ColorSRGB) const;

	// Rasterize opaque line without anti-aliasing
	void Line(float32 x0, float32 y0, float32 x1, float32 y1, uint32 ColorSRGB) const;
	// Rasterize blended line with anti-aliasing
	void LineBlended(float32 x0, float32 y0, float32 x1, float32 y1, uint32 ColorSRGB) const;

protected:
	v128 DecodeSRGBApprox(uint32 ColorSRGB) const;
	uint32 EncodeLinearApprox(v128 ColorLinear) const;

private:
	int m_Width = 0;
	int m_Height = 0;
	uint32* m_pPixels = nullptr;
};

// ----------------------------------------------------------------
// Function:	Pixel
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void FRasterizer::Pixel(int x, int y, uint32 ColorSRGB) const
{
	if (x >= 0 && y >= 0 && x < m_Width && y < m_Height)
		m_pPixels[y * m_Width + x] = ColorSRGB;
}

// ----------------------------------------------------------------
// Function:	PixelBlended
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void FRasterizer::PixelBlended(int x, int y, uint32 ColorSRGB, float32 Alpha) const
{
	PixelBlended(x, y, DecodeSRGBApprox(ColorSRGB), Alpha);
}

/*
================================================
FRasterizer::PixelBlended
================================================
*/
F_INLINE void FRasterizer::PixelBlended(int x, int y, v128 ColorLinear, float32 Alpha) const {
	if (Alpha > 0.0f && x >= 0 && y >= 0 && x < m_Width && y < m_Height)
	{
		const float32 AlphaInv = 1.0f - Alpha;
		const uint32 Src = m_pPixels[y * m_Width + x];

		v128 c = DecodeSRGBApprox(Src);
		c = v128::Mul(c, v128::Scalar(AlphaInv));
		c = v128::Add(c, v128::Mul(ColorLinear, v128::Scalar(Alpha)));
		m_pPixels[y * m_Width + x] = EncodeLinearApprox(c);
	}
}

// ----------------------------------------------------------------
// Function:	PixelBilinear
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void FRasterizer::PixelBilinear(float32 x, float32 y, uint32 ColorSRGB) const
{
	const auto xi = int(FMath::Floor(x));
	const auto yi = int(FMath::Floor(y));
	const auto xf = FMath::Frac(x);
	const auto yf = FMath::Frac(y);
	const auto xfinv = 1.0f - xf;
	const auto yfinv = 1.0f - yf;
	const v128 ColorLinear = DecodeSRGBApprox(ColorSRGB);

	PixelBlended(xi + 0, yi + 0, ColorLinear, xfinv * yfinv);
	PixelBlended(xi + 1, yi + 0, ColorLinear, xf * yfinv);
	PixelBlended(xi + 0, yi + 1, ColorLinear, xfinv * yf);
	PixelBlended(xi + 1, yi + 1, ColorLinear, xf * yf);
}

// ----------------------------------------------------------------
// Function:	DecodeSRGBApprox
// Description:	Decodes sRGB using the fast square approximation
// ----------------------------------------------------------------
F_INLINE v128 FRasterizer::DecodeSRGBApprox(uint32 ColorSRGB) const
{
	v128 c = v128::Cast_f32(v128::Load_i32(ColorSRGB & 0xFF, (ColorSRGB >> 8) & 0xFF, (ColorSRGB >> 16) & 0xFF, 0));
	c = v128::Mul(c, v128::Scalar(1.0f / 255.0f));
	return v128::Mul(c, c);
}

// ----------------------------------------------------------------
// Function:	EncodeLinearApprox
// Description:	Encodes linear color using the fast square-root approximation
// ----------------------------------------------------------------
F_INLINE uint32 FRasterizer::EncodeLinearApprox(v128 ColorLinear) const
{
	ColorLinear = v128::Sqrt(ColorLinear);
	ColorLinear = v128::Mul(ColorLinear, v128::Scalar(255.0f));
	return v128::Pack_uint8(ColorLinear);
}
