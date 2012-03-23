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
	int Advance;

	for (int i = iBegin; i < iEnd; i++)
	{
		pFont->GetGlyphMetrics(Text[i], FontSize, Advance);
		Width += Advance;
	}

	return Width;
}
