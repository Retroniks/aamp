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
	return InteralProcess(Text, pFont, FontSize, TextStyle, &LayoutRect, &rIntermediateGlyphData);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Measure
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::Measure(const FString& Text, FFont* pFont, int FontSize)
{
	return InteralProcess(Text, pFont, FontSize, 0, 0x0, 0x0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InteralProcess
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::InteralProcess(const FString& Text, FFont* pFont, int FontSize, int TextStyle, const FRect<int>* pLayoutRect, FArrayPOD<LIntermediateGlyphData>* pIntermediateGlyphData)
{
	FFontMetrics FontMetrics;
	pFont->GetMetrics(FontSize, FontMetrics);

	if (pIntermediateGlyphData)
	{
		pIntermediateGlyphData->Clear();
		pIntermediateGlyphData->Reserve(Text.GetLength());
	}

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
		case '|':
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
				pFont->GetGlyphInfo(*pText, FontSize, GlyphInfo);

				if (LeftSideGlyph)
				{
					// Kerning
					GlyphInfo.m_Offset.x += pFont->GetKerning(LeftSideGlyph, *pText);
				}

				ivec2 QuadMin = ivec2(PenX, PenY) + GlyphInfo.m_Offset;
				ivec2 QuadMax = QuadMin + (GlyphInfo.m_MaxUV - GlyphInfo.m_MinUV);

				if (pIntermediateGlyphData)
				{
					pIntermediateGlyphData->Expand(1);
					LIntermediateGlyphData& rGlyphData = pIntermediateGlyphData->GetLast();

					rGlyphData.m_Min = QuadMin;
					rGlyphData.m_Max = QuadMax;
					rGlyphData.m_MinUV = GlyphInfo.m_MinUV;
					rGlyphData.m_MaxUV = GlyphInfo.m_MaxUV;
				}

				PenX += GlyphInfo.m_AdvanceX;
				LineMinX = FMin(LineMinX, QuadMin.x);
				LineMaxX = FMax(LineMaxX, QuadMax.x);

				if (pLayoutRect && PenX >= pLayoutRect->GetWidth())
				{
					if (TextStyle & F_TEXTSTYLE_WORDWRAP)
						bNewLine = true;
					else if (!(TextStyle & (F_TEXTSTYLE_ALIGN_H_RIGHT | F_TEXTSTYLE_ALIGN_H_CENTER)))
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
			if (pLayoutRect)
			{
				int HorizontalOffset = 0;
				int nIntermediateGlyphData = pIntermediateGlyphData->GetLength();

				if (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER)
					HorizontalOffset = (pLayoutRect->GetWidth() - LineWidth) / 2 - LineMinX;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT)
					HorizontalOffset = pLayoutRect->GetWidth() - LineWidth - LineMinX;

				if (HorizontalOffset)
				{
					for (int i = iFirstLineGlyphData; i < nIntermediateGlyphData; i++)
					{
						LIntermediateGlyphData& rGlyphData = (*pIntermediateGlyphData)[i];
						rGlyphData.m_Min.x += HorizontalOffset;
						rGlyphData.m_Max.x += HorizontalOffset;
					}
				}

				iFirstLineGlyphData = nIntermediateGlyphData;
			}

			PenX = 0;
			PenY += FontMetrics.m_Height;
			LineMinX = F_INT32_MAX;
			LineMaxX = F_INT32_MIN;
			LeftSideGlyph = 0;
			bIgnoreLine = false;
			nLines++;

			// Abort if we have went passed the layout rect
			if (pLayoutRect && PenY > pLayoutRect->GetHeight())
				break;
		}
	}

	int TextBlockHeight = (nLines - 1)*FontMetrics.m_Height + FontMetrics.m_Ascender + FontMetrics.m_Descender;

	// Align text piece vertically
	if (pLayoutRect)
	{
		int nIntermediateGlyphData = pIntermediateGlyphData->GetLength();
		if (nIntermediateGlyphData > 0)
		{
			ivec2 Offset = pLayoutRect->GetTopLeftPosition();
			Offset.y += FontMetrics.m_VisualAscender;

			if (TextStyle & (F_TEXTSTYLE_ALIGN_V_CENTER | F_TEXTSTYLE_ALIGN_V_BOTTOM))
			{
				if (TextStyle & F_TEXTSTYLE_ALIGN_V_CENTER)
					Offset.y += (pLayoutRect->GetHeight() - TextBlockHeight) / 2;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_V_BOTTOM)
					Offset.y += pLayoutRect->GetHeight() - TextBlockHeight;
			}

			for (int i = 0; i < nIntermediateGlyphData; i++)
			{
				LIntermediateGlyphData& rGlyphData = (*pIntermediateGlyphData)[i];
				rGlyphData.m_Min += Offset;
				rGlyphData.m_Max += Offset;
			}
		}
	}

	return ivec2(TextBlockWidth, TextBlockHeight);
}
