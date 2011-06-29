// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "canvas.h"
#include "font.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FCanvas::MeasureText(FFont* pFont, int FontSize, const FString& Text)
{
	return MeasureText(pFont, FontSize, Text, 0, Text.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FCanvas::MeasureText(FFont* pFont, int FontSize, const FString& Text, int iBegin, int iEnd)
{
	pFont->CacheString(Text, FontSize);

	iEnd = FClamp(iEnd, 0, Text.GetLength());

	F_ASSERT(iBegin <= iEnd);

	int Width = 0;
	int Advance;

	for (int i = iBegin; i < iEnd; i++)
	{
		pFont->GetGlyphMetrics(Text[i], FontSize, Advance);
		Width += Advance;
	}

	return Width;
}
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FCanvas::PaintTexture(const FCanvasRect& Rect, const FTextureSP& Texture, const FColor32& Color, ERenderDriverBlendMode BlendMode)
{
	PaintTexture(Rect, Texture.GetPtr(), Color, BlendMode);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FCanvas::PaintTexture(const FCanvasRect& Rect, const FCanvasRect& RectUV, const FTextureSP& Texture, const FColor32& Color, ERenderDriverBlendMode BlendMode)
{
	PaintTexture(Rect, RectUV, Texture.GetPtr(), Color, BlendMode);
}
