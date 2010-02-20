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
int NFramework::CCanvas::MeasureText(CFont *pFont, int FontSize, const CString &Text)
{
	return MeasureText(pFont, FontSize, Text, 0, Text.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CCanvas::MeasureText(CFont *pFont, int FontSize, const CString &Text, int iBegin, int iEnd)
{
	iEnd = Clamp(iEnd, 0, Text.GetLength());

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
