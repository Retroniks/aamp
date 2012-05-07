// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: textprocessor.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/font.h>
#include "textprocessor.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Build
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::Build(const FRect<int>& LayoutRect, const FString& Text, FFont* pFont, int FontSize, int TextStyle, FArrayPOD<LIntermediateGlyphData>& rIntermediateGlyphData)
{
	FFontMetrics FontMetrics;
	pFont->GetMetrics(FontSize, FontMetrics);

	rIntermediateGlyphData.Clear();
	rIntermediateGlyphData.Reserve(Text.GetLength());

	FFontGlyphInfo GlyphInfo;

	int PenX = 0;
	int PenY = 0;
	int nLines = 0;
	int LineMinX = F_INT32_MAX;
	int LineMaxX = F_INT32_MIN;
	int TextBlockWidth = 0;
	int iFirstLineGlyphData = 0;
	bool bIgnoreLine = false;

	uint32 LeftSideGlyph = 0;

	const char* pText = Text.GetPtr();

	// Build m_IntermediateGlyphData
	for (; *pText; pText++)
	{
		bool bNewLine = *(pText+1) == 0;

		switch (*pText)
		{
			// New Line
		case '\n':
			bNewLine = true;
			break;
			// Set attributes
		case '\a':
			break;
			// Character
		default:
			if (!bIgnoreLine)
			{
				rIntermediateGlyphData.Expand(1);
				LIntermediateGlyphData& rGlyphData = rIntermediateGlyphData.GetLast();

				pFont->GetGlyphInfo(*pText, FontSize, GlyphInfo);

				if (LeftSideGlyph)
				{
					// Kerning
					GlyphInfo.m_Offset.x += pFont->GetKerning(LeftSideGlyph, *pText);
				}

				ivec2 QuadMin = ivec2(PenX, PenY) + GlyphInfo.m_Offset;
				ivec2 QuadMax = QuadMin + (GlyphInfo.m_MaxUV - GlyphInfo.m_MinUV);

				rGlyphData.m_Min = QuadMin;
				rGlyphData.m_Max = QuadMax;
				rGlyphData.m_MinUV = GlyphInfo.m_MinUV;
				rGlyphData.m_MaxUV = GlyphInfo.m_MaxUV;

				PenX += GlyphInfo.m_AdvanceX;
				LineMinX = FMin(LineMinX, QuadMin.x);
				LineMaxX = FMax(LineMaxX, QuadMax.x);

				if (PenX >= LayoutRect.GetWidth())
				{
					if (TextStyle & F_TEXTSTYLE_WORDWRAP)
						bNewLine = true;
					else
						bIgnoreLine = true;
				}

				LeftSideGlyph = *pText;
			}
		}

		if (bNewLine)
		{
			int LineWidth = (LineMaxX - LineMinX);
			TextBlockWidth = FMax(TextBlockWidth, LineWidth);

			// Align line horizontally
			{
				int HorizontalOffset = 0;

				if (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER)
					HorizontalOffset = (LayoutRect.GetWidth() - LineWidth) / 2 - LineMinX;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT)
					HorizontalOffset = LayoutRect.GetWidth() - LineWidth - LineMinX;

				if (HorizontalOffset)
				{
					int nIntermediateGlyphData = rIntermediateGlyphData.GetLength();
					for (int i = iFirstLineGlyphData; i < nIntermediateGlyphData; i++)
					{
						rIntermediateGlyphData[i].m_Min.x += HorizontalOffset;
						rIntermediateGlyphData[i].m_Max.x += HorizontalOffset;
					}
				}
			}

			PenX = 0;
			PenY += FontMetrics.m_Height;
			LineMinX = F_INT32_MAX;
			LineMaxX = F_INT32_MIN;
			LeftSideGlyph = 0;
			bIgnoreLine = false;
			nLines++;

			iFirstLineGlyphData = rIntermediateGlyphData.GetLength();

			// Abort if we have went passed the layout rect
			if (PenY > LayoutRect.GetHeight())
				break;
		}
	}

	int TextBlockHeight = (nLines - 1)*FontMetrics.m_Height + FontMetrics.m_Ascender + FontMetrics.m_Descender;

	// Add quads for all processed glyphs
	int nIntermediateGlyphData = rIntermediateGlyphData.GetLength();
	if (nIntermediateGlyphData > 0)
	{
		ivec2 Offset = LayoutRect.GetTopLeftPosition();
		Offset.y += FontMetrics.m_VisualAscender;

		// Align text piece vertically
		if (TextStyle & (F_TEXTSTYLE_ALIGN_V_CENTER | F_TEXTSTYLE_ALIGN_V_BOTTOM))
		{
			if (TextStyle & F_TEXTSTYLE_ALIGN_V_CENTER)
				Offset.y += (LayoutRect.GetHeight() - TextBlockHeight) / 2;
			else if (TextStyle & F_TEXTSTYLE_ALIGN_V_BOTTOM)
				Offset.y += LayoutRect.GetHeight() - TextBlockHeight;
		}

		for (int i = 0; i < nIntermediateGlyphData; i++)
		{
			LIntermediateGlyphData& GlyphData = rIntermediateGlyphData[i];
			GlyphData.m_Min += Offset;
			GlyphData.m_Max += Offset;
		}
	}

	return ivec2(TextBlockWidth, TextBlockHeight);
}
