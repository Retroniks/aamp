// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: canvas.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/font.h> // TEMP!!!!!
#include "canvas.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FCanvas::MeasureText(FFont* pFont, int FontSize, const FString& Text) const
{
	return MeasureText(pFont, FontSize, Text, 0, Text.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FCanvas::MeasureText(FFont* pFont, int FontSize, const FString& Text, int iBegin, int iEnd) const
{
	pFont->CacheString(Text, FontSize);

	iEnd = FClamp(iEnd, 0, Text.GetLength());

	F_ASSERT(iBegin <= iEnd);

	int Width = 0;
	FFontGlyphInfo GlyphInfo;

	for (int i = iBegin; i < iEnd; i++)
	{
		pFont->GetGlyphInfo(Text[i], FontSize, GlyphInfo);
		Width += GlyphInfo.m_AdvanceX;
	}

	return Width;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FCanvas::PaintFrame(const FCanvasRect& Rect, const FColor32& Color, FRenderDriverBlendMode BlendMode)
{
	const ivec2& Min = Rect.GetTopLeftPosition();
	const ivec2& Max = Rect.GetBottomRightPosition();

	PaintRect(FCanvasRect(Min.x, Min.y, Min.x + 1, Max.y), Color, BlendMode);
	PaintRect(FCanvasRect(Max.x - 1, Min.y, Max.x, Max.y), Color, BlendMode);
	PaintRect(FCanvasRect(Min.x, Min.y, Max.x, Min.y + 1), Color, BlendMode);
	PaintRect(FCanvasRect(Min.x, Max.y - 1, Max.x, Max.y), Color, BlendMode);
}
