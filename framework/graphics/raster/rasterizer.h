// ----------------------------------------------------------------
// File: rasterizer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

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

	// Rasterize pixel
	void Pixel(int x, int y, uint32 Color) const;
	// Rasterize pixel with blending
	void PixelBlended(int x, int y, uint32 Color, float Alpha) const;
	// Rasterize sub-pixel with bilinear weights
	void PixelBilinear(fp32 x, fp32 y, uint32 Color) const;

	// Rasterize opaque line without anti-aliasing
	void Line(fp32 x0, fp32 y0, fp32 x1, fp32 y1, uint32 Color) const;
	// Rasterize blended line with anti-aliasing
	void WuLine(fp32 x0, fp32 y0, fp32 x1, fp32 y1, uint32 Color) const;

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
F_INLINE void FRasterizer::PixelBlended(int x, int y, uint32 Color, float Alpha) const
{
	if (Alpha >= 1.0f)
	{
		Pixel(x, y, Color);
	}
	else if (Alpha > 0.0f && x >= 0 && y >= 0 && x < m_Width && y < m_Height)
	{
		const fp32 AlphaInv = 1.0f - Alpha;

		uint32 Src = m_pPixels[y * m_Width + x];
		uint32 Dest = 0xFF000000;

		const float ColorAlpha = (Color >> 24) * (1.0f / 255.0f);
		Alpha *= ColorAlpha;

		for (int i = 0; i < 3; i++)
		{
			const fp32 SrcComponent = FMath::Square((Src & 0xFF) * (1.0f / 255.0f));
			const fp32 ColorComponent = FMath::Square((Color & 0xFF) * (1.0f / 255.0f));
			const float BlendedComponent = FMath::Sqrt(SrcComponent * AlphaInv + ColorComponent * Alpha);
				
			Dest |= (uint32)FMath::RoundToInt32(BlendedComponent * 255.0f) << (i * 8);
			Src >>= 8;
			Color >>= 8;
		}

		m_pPixels[y * m_Width + x] = Dest;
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
