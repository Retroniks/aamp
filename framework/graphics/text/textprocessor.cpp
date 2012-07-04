// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: textprocessor.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/font.h>
#include <framework/graphics/text/fontcache.h>
#include "textprocessor.h"

FFontCache* FTextProcessor::ms_pFontCache = 0x0;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Measure
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::Measure(const FString& Text, const FFont& Font)
{
	return InteralProcess(Text, Font, 0, 0x0, 0x0, 0x0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::BuildGeometry(const FRect<int>& LayoutRect, const FString& Text, const FFont& Font, int TextStyle, FArrayPOD<LGlyphGeometry>& rGlyphGeometry, const FTextEditParams* pTextEditParams)
{
	return InteralProcess(Text, Font, TextStyle, &LayoutRect, &rGlyphGeometry, pTextEditParams);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InteralProcess
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::InteralProcess(const FString& Text, const FFont& Font, int TextStyle, const FRect<int>* pLayoutRect, FArrayPOD<LGlyphGeometry>* pGlyphGeometry, const FTextEditParams* pTextEditParams)
{
	F_ASSERT2(ms_pFontCache, "A font cache instance needs to be set in order for FTextProcessor to work");

	FFontMetrics FontMetrics = Font.GetMetrics();
	LTextEditState TextEditState(pTextEditParams);

	if (pGlyphGeometry)
	{
		pGlyphGeometry->Clear();
		pGlyphGeometry->Reserve(Text.GetLength());
	}

	int PenX = 0;
	int PenY = 0;
	int nLines = 0;
	int nChars = 0;
	int LineMinX = F_INT32_MAX;
	int LineMaxX = F_INT32_MIN;
	int TextBlockWidth = 0;
	int iFirstLineGlyphData = 0;
	bool bIgnoreLine = false;
	uint32 LeftSideGlyph = 0;

	if (pTextEditParams && pGlyphGeometry)
		BuildTextEditGeometry(TextEditState, FontMetrics, PenX, PenY, nChars, false, *pGlyphGeometry);

	const char* pText = Text.GetPtr();
	for (; *pText; pText++)
	{
		bool bLineBreak = false;
		bool bLastChar = pText[1] == 0;

		switch (*pText)
		{
			// Ignore
		case '\r':
			break;
			// New Line
		case '|':
		case '\n':
			bLineBreak = true;
			break;
			// Set attributes
		case '\a':
			break;
			// Character
		default:
			if (!bIgnoreLine)
			{
				const FCachedGlyph& CachedGlyph = ms_pFontCache->CacheGlyph(Font, *pText);

				ivec2 QuadMin = ivec2(PenX, PenY) + CachedGlyph.m_Offset;
				ivec2 QuadMax = QuadMin + (CachedGlyph.m_MaxUV - CachedGlyph.m_MinUV);

				// Kerning
				if (LeftSideGlyph)
				{
					int Kerning = Font.GetKerning(LeftSideGlyph, *pText);
					QuadMin[0] += Kerning;
					QuadMax[0] += Kerning;
				}

				if (pGlyphGeometry)
				{
					pGlyphGeometry->Expand(1);
					LGlyphGeometry& rGlyphGeometry = pGlyphGeometry->GetLast();

					rGlyphGeometry.m_Min = QuadMin;
					rGlyphGeometry.m_Max = QuadMax;
					rGlyphGeometry.m_MinUV = CachedGlyph.m_MinUV;
					rGlyphGeometry.m_MaxUV = CachedGlyph.m_MaxUV;
				}

				PenX += CachedGlyph.m_AdvanceX;
				LineMinX = FMin(LineMinX, QuadMin.x);
				LineMaxX = FMax(LineMaxX, QuadMax.x);

				if (pLayoutRect && PenX >= pLayoutRect->GetWidth())
				{
					if (TextStyle & F_TEXTSTYLE_WORDWRAP)
						bLineBreak = true;
					else if (!(TextStyle & (F_TEXTSTYLE_ALIGN_H_RIGHT | F_TEXTSTYLE_ALIGN_H_CENTER)))
						bIgnoreLine = true;
				}

				LeftSideGlyph = *pText;
			}
		}
		
		// Increase the number of characters processed
		nChars++;

		// Enter this block on a new line or on the last character
		if (bLineBreak || bLastChar)
		{
			// Calculate the width of this line and update the max width of any line
			int LineWidth = (LineMaxX - LineMinX);
			TextBlockWidth = FMax(TextBlockWidth, LineWidth);

			// Align line horizontally
			if (pLayoutRect)
			{
				int HorizontalOffset = 0;
				int nGlyphGeometry = pGlyphGeometry->GetLength();

				if (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER)
					HorizontalOffset = (pLayoutRect->GetWidth() - LineWidth) / 2 - LineMinX;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT)
					HorizontalOffset = pLayoutRect->GetWidth() - LineWidth - LineMinX;

				if (HorizontalOffset)
				{
					for (int i = iFirstLineGlyphData; i < nGlyphGeometry; i++)
					{
						LGlyphGeometry& rGlyphGeometry = (*pGlyphGeometry)[i];
						rGlyphGeometry.m_Min[0] += HorizontalOffset;
						rGlyphGeometry.m_Max[0] += HorizontalOffset;
					}
				}

				iFirstLineGlyphData = nGlyphGeometry;
			}

			// Move the pen to the next line only on a line break (not on the last character)
			if (bLineBreak)
			{
				PenX = 0;
				PenY += FontMetrics.m_Height;
			}

			LineMinX = F_INT32_MAX;
			LineMaxX = F_INT32_MIN;
			LeftSideGlyph = 0;
			bIgnoreLine = false;
			nLines++;

			// Abort if we have went passed the layout rect
			if (pLayoutRect && PenY > pLayoutRect->GetHeight())
				break;
		}

		if (pTextEditParams && pGlyphGeometry)
			BuildTextEditGeometry(TextEditState, FontMetrics, PenX, PenY, nChars, !bLastChar && pText[1] == '\n', *pGlyphGeometry);
	}

	int TextBlockHeight = (nLines - 1)*FontMetrics.m_Height + FontMetrics.m_Ascender + FontMetrics.m_Descender;

	// Align text piece vertically
	if (pLayoutRect)
	{
		int nGlyphGeometry = pGlyphGeometry->GetLength();
		if (nGlyphGeometry > 0)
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

			for (int i = 0; i < nGlyphGeometry; i++)
			{
				LGlyphGeometry& rGlyphGeometry = (*pGlyphGeometry)[i];
				rGlyphGeometry.m_Min += Offset;
				rGlyphGeometry.m_Max += Offset;
			}
		}
	}

	return ivec2(TextBlockWidth, TextBlockHeight);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildTextEditGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextProcessor::BuildTextEditGeometry(LTextEditState& rState, const FFontMetrics& FontMetrics, int PenX, int PenY, int PenPosition, bool bLineBreak, FArrayPOD<LGlyphGeometry>& rGlyphGeometry)
{
	const FTextEditParams* pTextEditParams = rState.m_pParams;

	// Cursor
	if (pTextEditParams->m_bPaintCursor && pTextEditParams->m_CursorPosition == PenPosition)
	{
		rGlyphGeometry.Expand(1);
		LGlyphGeometry& rCursorGeometry = rGlyphGeometry.GetLast();

		rCursorGeometry.m_Type = GEOMETRY_CURSOR;
		rCursorGeometry.m_Min = ivec2(PenX + 0, PenY - FontMetrics.m_VisualAscender - 2);
		rCursorGeometry.m_Max = ivec2(PenX + 1, PenY - FontMetrics.m_Descender);
	}

	// Selection
	if (pTextEditParams->m_bPaintSelection)
	{
		int SelectionStart = FMin(pTextEditParams->m_CursorPosition, pTextEditParams->m_SelectionPosition);
		int SelectionEnd = FMax(pTextEditParams->m_CursorPosition, pTextEditParams->m_SelectionPosition);

		if (rState.m_SelectionState == SELECTION_NOT_STARTED && PenPosition == SelectionStart ||
			rState.m_SelectionState == SELECTION_START_ON_NEXT_LINE && !bLineBreak)
		{
			rState.m_SelectionState = SELECTION_STARTED;
			rState.m_SelectionStartX = PenX;
		}
		else if (rState.m_SelectionState == SELECTION_STARTED && (PenPosition == SelectionEnd || bLineBreak))
		{
			rGlyphGeometry.Expand(1);
			LGlyphGeometry& rCursorGeometry = rGlyphGeometry.GetLast();

			rCursorGeometry.m_Type = GEOMETRY_SELECTION;
			rCursorGeometry.m_Min = ivec2(rState.m_SelectionStartX, PenY - FontMetrics.m_VisualAscender - 2);
			rCursorGeometry.m_Max = ivec2(PenX, PenY - FontMetrics.m_Descender);

			if (bLineBreak && SelectionEnd > PenPosition + 1)
				rState.m_SelectionState = SELECTION_START_ON_NEXT_LINE;
			else
				rState.m_SelectionState = SELECTION_NOT_STARTED;
		}
	}
}
