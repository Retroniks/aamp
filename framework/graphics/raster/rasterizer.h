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
// Description: Software rasterizer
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
	void Pixel(int x, int y, uint32 Color) const;
	// Rasterize alpha-blended pixel
	void PixelBlended(int x, int y, uint32 Color, fp32 Alpha) const;
	void PixelBlended(int x, int y, v128 ColorLinear, fp32 Alpha) const;
	// Rasterize sub-pixel with bilinear weights
	void PixelBilinear(fp32 x, fp32 y, uint32 Color) const;

	// Rasterize opaque line without anti-aliasing
	void Line(fp32 x0, fp32 y0, fp32 x1, fp32 y1, uint32 Color) const;
	// Rasterize blended line with anti-aliasing
	void LineBlended(fp32 x0, fp32 y0, fp32 x1, fp32 y1, uint32 Color) const;

protected:
	v128 ToLinearColor(uint32 Color) const;

private:
	int m_Width = 0;
	int m_Height = 0;
	uint32* m_pPixels = nullptr;
};

// ----------------------------------------------------------------
// Function:	Pixel
// Description: N/A
// ----------------------------------------------------------------
F_INLINE void FRasterizer::Pixel(int x, int y, uint32 Color) const
{
	if (x >= 0 && y >= 0 && x < m_Width && y < m_Height)
		m_pPixels[y * m_Width + x] = Color;
}

// ----------------------------------------------------------------
// Function:	PixelBlended
// Description: N/A
// ----------------------------------------------------------------
F_INLINE void FRasterizer::PixelBlended(int x, int y, uint32 Color, fp32 Alpha) const
{
	PixelBlended(x, y, ToLinearColor(Color), Alpha);
}

/*
================================================
FRasterizer::PixelBlended
================================================
*/
F_INLINE void FRasterizer::PixelBlended(int x, int y, v128 ColorLinear, fp32 Alpha) const {
	if (Alpha > 0.0f && x >= 0 && y >= 0 && x < m_Width && y < m_Height)
	{
		const v128 v128_255 = v128::Scalar(255.0f);
		const v128 v128_255_rcp = v128::Scalar(1.0f / 255.0f);
		const fp32 AlphaInv = 1.0f - Alpha;
		const uint32 Src = m_pPixels[y * m_Width + x];

		v128 c = v128::Cast_f32(v128::Load_i32(Src & 0xFF, (Src >> 8) & 0xFF, (Src >> 16) & 0xFF, 0));
		c = v128::Mul(c, v128_255_rcp);
		c = v128::Mul(c, c);
		c = v128::Mul(c, v128::Scalar(AlphaInv));
		c = v128::Add(c, v128::Mul(ColorLinear, v128::Scalar(Alpha)));
		c = v128::Sqrt(c);
		c = v128::Mul(c, v128_255);

		m_pPixels[y * m_Width + x] = v128::Pack_uint8(c);
	}
}

// ----------------------------------------------------------------
// Function:	PixelBilinear
// Description: N/A
// ----------------------------------------------------------------
F_INLINE void FRasterizer::PixelBilinear(fp32 x, fp32 y, uint32 Color) const
{
	const auto xi = int(FMath::Floor(x));
	const auto yi = int(FMath::Floor(y));
	const auto xf = FMath::Frac(x);
	const auto yf = FMath::Frac(y);
	const auto xfinv = 1.0f - xf;
	const auto yfinv = 1.0f - yf;

	PixelBlended(xi + 0, yi + 0, Color, xfinv * yfinv);
	PixelBlended(xi + 1, yi + 0, Color, xf * yfinv);
	PixelBlended(xi + 0, yi + 1, Color, xfinv * yf);
	PixelBlended(xi + 1, yi + 1, Color, xf * yf);
}

// ----------------------------------------------------------------
// Function:	ToLinearColor
// Description: N/A
// ----------------------------------------------------------------
F_INLINE v128 FRasterizer::ToLinearColor(uint32 Color) const
{
	v128 c = v128::Cast_f32(v128::Load_i32(Color & 0xFF, (Color >> 8) & 0xFF, (Color >> 16) & 0xFF, 0));
	c = v128::Mul(c, v128::Scalar(1.0f / 255.0f));
	return v128::Mul(c, c);
}
