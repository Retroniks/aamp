// ----------------------------------------------------------------
// File: rasterizer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/base/memory/memory.h>
#include "rasterizer.h"

// ----------------------------------------------------------------
// Function:	Begin
// Description:	N/A
// ----------------------------------------------------------------
void FRasterizer::Begin(int Width, int Height, uint32* pPixels)
{
	F_ASSERT(Width > 0 && Height > 0);

	m_Width = Width;
	m_Height = Height;
	m_pPixels = pPixels;
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FRasterizer::Clear()
{
	FMemory::Fill(m_pPixels, m_Width * m_Height * 4, 0);
}

// ----------------------------------------------------------------
// Function:	Line
// Description:	N/A
// ----------------------------------------------------------------
void FRasterizer::Line(float32 x0, float32 y0, float32 x1, float32 y1, uint32 ColorSRGB) const
{
	// DDA
	const auto dx = x1 - x0;
	const auto dy = y1 - y0;
	const auto dxAbs = FMath::Abs(dx);
	const auto dyAbs = FMath::Abs(dy);

	uint nSteps = (uint)FMath::Ceil(dxAbs > dyAbs ? dxAbs : dyAbs);

	const auto xIncrement = dx / nSteps;
	const auto yIncrement = dy / nSteps;
	auto x = x0;
	auto y = y0;

	do
	{
		Pixel(FMath::RoundToInt32(x), FMath::RoundToInt32(y), ColorSRGB);
		x += xIncrement;
		y += yIncrement;
	} while (nSteps-- > 0);
}

// ----------------------------------------------------------------
// Function:	LineBlended
// Description:	Anti-aliased line using Wu's algorithm
// ----------------------------------------------------------------
void FRasterizer::LineBlended(float32 x0, float32 y0, float32 x1, float32 y1, uint32 ColorSRGB) const
{
	const v128 ColorLinear = DecodeSRGBApprox(ColorSRGB);
	const bool bSteep = FMath::Abs(y1 - y0) > FMath::Abs(x1 - x0);

	// If the line is steep, swap x and y coordinates
	if (bSteep)
	{
		FSwap(x0, y0);
		FSwap(x1, y1);
	}

	// Ensure line is drawn from left to right
	if (x0 > x1)
	{
		FSwap(x0, x1);
		FSwap(y0, y1);
	}

	// Calculate the slope (gradient)
	const auto dx = x1 - x0;
	const auto dy = y1 - y0;
	const auto Gradient = dx == 0.0f ? 1.0f : dy / dx;

	// Handle first endpoint
	auto xEnd = FMath::Round(x0);
	auto yEnd = y0 + Gradient * (xEnd - x0);
	auto xGap = FMath::FracReverse(x0 + 0.5f);

	const int xPixel1 = (int)xEnd;
	const int yPixel1 = (int)FMath::Floor(yEnd);

	if (bSteep)
	{
		PixelBlended(yPixel1, xPixel1, ColorLinear, FMath::FracReverse(yEnd) * xGap);
		PixelBlended(yPixel1 + 1, xPixel1, ColorLinear, FMath::Frac(yEnd) * xGap);
	}
	else
	{
		PixelBlended(xPixel1, yPixel1, ColorLinear, FMath::FracReverse(yEnd) * xGap);
		PixelBlended(xPixel1, yPixel1 + 1, ColorLinear, FMath::Frac(yEnd) * xGap);
	}

	auto yIntersection = yEnd + Gradient; // First y-intersection for the main loop

	// Handle second endpoint
	xEnd = FMath::Round(x1);
	yEnd = y1 + Gradient * (xEnd - x1);
	xGap = FMath::Frac(x1 + 0.5f);

	const int xPixel2 = (int)xEnd;
	const int yPixel2 = (int)FMath::Floor(yEnd);

	if (bSteep)
	{
		PixelBlended(yPixel2, xPixel2, ColorLinear, FMath::FracReverse(yEnd) * xGap);
		PixelBlended(yPixel2 + 1, xPixel2, ColorLinear, FMath::Frac(yEnd) * xGap);
	}
	else
	{
		PixelBlended(xPixel2, yPixel2, ColorLinear, FMath::FracReverse(yEnd) * xGap);
		PixelBlended(xPixel2, yPixel2 + 1, ColorLinear, FMath::Frac(yEnd) * xGap);
	}

	// Main loop: draw the line between the two endpoints
	if (bSteep)
	{
		for (int x = xPixel1 + 1; x < xPixel2; x++)
		{
			PixelBlended((int)FMath::Floor(yIntersection), x, ColorLinear, FMath::FracReverse(yIntersection));
			PixelBlended((int)FMath::Floor(yIntersection) + 1, x, ColorLinear, FMath::Frac(yIntersection));
			yIntersection += Gradient;
		}
	}
	else
	{
		for (int x = xPixel1 + 1; x < xPixel2; x++)
		{
			PixelBlended(x, (int)FMath::Floor(yIntersection), ColorLinear, FMath::FracReverse(yIntersection));
			PixelBlended(x, (int)FMath::Floor(yIntersection) + 1, ColorLinear, FMath::Frac(yIntersection));
			yIntersection += Gradient;
		}
	}
}
