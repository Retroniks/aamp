// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: textprocessor.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/font.h>
#include <framework/graphics/text/glyphcache.h>
#include "textprocessor.h"

FGlyphCache* FTextProcessor::ms_pGlyphCache = nullptr;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Measure
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::Measure(const FString& Text, const FFont* pFont)
{
	return InteralProcess(Text, pFont, 0, nullptr, nullptr, nullptr);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::BuildGeometry(const FRect<int>& LayoutRect, const FString& Text, const FFont* pFont, int TextStyle, FArrayPOD<LTextGeometry>& rTextGeometry, const FTextEditParams* pTextEditParams)
{
	return InteralProcess(Text, pFont, TextStyle, &LayoutRect, &rTextGeometry, pTextEditParams);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InteralProcess
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTextProcessor::InteralProcess(const FString& Text, const FFont* pFont, int TextStyle, const FRect<int>* pLayoutRect, FArrayPOD<LTextGeometry>* pTextGeometry, const FTextEditParams* pTextEditParams)
{
	F_ASSERT2(ms_pGlyphCache, "A font cache instance needs to be set in order for FTextProcessor to work");

	FFontMetrics FontMetrics = pFont->GetMetrics();
	LTextEditState TextEditState(pTextEditParams);

	if (pTextGeometry)
	{
		pTextGeometry->Clear();
		pTextGeometry->Reserve(Text.GetLength());
	}

	int PenX = 0;
	int PenY = 0;
	int nLines = 0;
	int nChars = 0;
	int TextOffsetH = 0;
	int iFirstLineGlyphData = 0;
	int LineMinX = F_INT32_MAX;
	int LineMaxX = F_INT32_MIN;
	int TextBlockWidth = 0;
	uint32 LeftSideGlyph = 0;
	bool bIgnoreLine = false;

	const int Length = Text.GetLength();
	const char* pText = Text.GetPtr();

	for (int i = 0; i <= Length; i++)
	{
		const char Char = pText[i];

		bool bLineBreak = Char == '\n';
		bool bTerminator = Char == 0;

		int PenPosition = nChars;

		if (pTextEditParams && pTextGeometry)
		{
			BuildTextEditGeometry(TextEditState, FontMetrics, PenX, PenY, PenPosition, bLineBreak, *pTextGeometry);
			
			// If the caret is outside the right edge, move everything so to make the caret visible
			if (pLayoutRect && pTextEditParams->m_CaretPosition == PenPosition && PenX > pLayoutRect->GetWidth())
			{
				TextOffsetH -= PenX - pLayoutRect->GetWidth();
			}
		}

		switch (Char)
		{
			// Ignore
		case 0:
		case '\n':
		case '\r':
			break;
			// Set attributes
		case '\a':
			break;
			// Character
		default:
			if (!bIgnoreLine)
			{
				const FCachedGlyph& CachedGlyph = ms_pGlyphCache->CacheGlyph(pFont, Char);

				ivec2 QuadMin = ivec2(PenX, PenY) + CachedGlyph.m_Offset;
				ivec2 QuadMax = QuadMin + (CachedGlyph.m_MaxUV - CachedGlyph.m_MinUV);

				// Kerning
				if (LeftSideGlyph)
				{
					int Kerning = pFont->GetKerning(LeftSideGlyph, Char);
					QuadMin[0] += Kerning;
					QuadMax[0] += Kerning;
				}

				if (pTextGeometry)
				{
					pTextGeometry->Expand(1);
					LTextGeometry& rTextGeometry = pTextGeometry->GetLast();

					rTextGeometry.m_Min = QuadMin;
					rTextGeometry.m_Max = QuadMax;
					rTextGeometry.m_MinUV = CachedGlyph.m_MinUV;
					rTextGeometry.m_MaxUV = CachedGlyph.m_MaxUV;
				}

				PenX += CachedGlyph.m_AdvanceX;
				LineMinX = FMin(LineMinX, QuadMin.x);
				LineMaxX = FMax(LineMaxX, QuadMax.x);

				if (pLayoutRect && PenX >= pLayoutRect->GetWidth())
				{
					bool bPastCaret = pTextEditParams == nullptr || PenPosition > pTextEditParams->m_CaretPosition;

					if (TextStyle & F_TEXTSTYLE_WORDWRAP)
						bLineBreak = true;
					else if (bPastCaret && !(TextStyle & (F_TEXTSTYLE_ALIGN_H_RIGHT | F_TEXTSTYLE_ALIGN_H_CENTER)))
						bIgnoreLine = true;
				}

				LeftSideGlyph = Char;
			}
		}

		// Move the pen to the next line on a line break
		if (bLineBreak)
		{
			PenX = 0;
			PenY += FontMetrics.m_Height;
		}

		// Increase the number of characters processed
		nChars++;

		// Enter this block on a new line or on the last character
		if (bLineBreak || bTerminator)
		{
			// Calculate the width of this line and update the max width of any line
			int LineWidth = (LineMaxX > LineMinX) ? (LineMaxX - LineMinX) : 0;
			TextBlockWidth = FMax(TextBlockWidth, LineWidth);

			// Align line horizontally
			if (pLayoutRect)
			{
				int HorizontalOffset = 0;
				int nTextGeometry = pTextGeometry->GetLength();

				if (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER)
					HorizontalOffset = (pLayoutRect->GetWidth() - LineWidth) / 2 - LineMinX;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT)
					HorizontalOffset = pLayoutRect->GetWidth() - LineWidth - LineMinX;

				if (HorizontalOffset)
				{
					for (int i = iFirstLineGlyphData; i < nTextGeometry; i++)
					{
						LTextGeometry& rTextGeometry = (*pTextGeometry)[i];
						rTextGeometry.m_Min[0] += HorizontalOffset;
						rTextGeometry.m_Max[0] += HorizontalOffset;
					}
				}

				iFirstLineGlyphData = nTextGeometry;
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
	}

	int TextBlockHeight = GetTextBlockHeight(FontMetrics, nLines);

	// Align text piece vertically
	if (pLayoutRect)
	{
		int nTextGeometry = pTextGeometry->GetLength();
		if (nTextGeometry > 0)
		{
			ivec2 Offset = pLayoutRect->GetTopLeftPosition();
			Offset.x += TextOffsetH;
			Offset.y += FontMetrics.m_VisualAscender;

			if (TextStyle & (F_TEXTSTYLE_ALIGN_V_CENTER | F_TEXTSTYLE_ALIGN_V_BOTTOM))
			{
				if (TextStyle & F_TEXTSTYLE_ALIGN_V_CENTER)
					Offset.y += (pLayoutRect->GetHeight() - TextBlockHeight) / 2;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_V_BOTTOM)
					Offset.y += pLayoutRect->GetHeight() - TextBlockHeight;
			}

			for (int i = 0; i < nTextGeometry; i++)
			{
				LTextGeometry& rTextGeometry = (*pTextGeometry)[i];
				rTextGeometry.m_Min += Offset;
				rTextGeometry.m_Max += Offset;
			}
		}
	}

	return ivec2(TextBlockWidth, TextBlockHeight);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildTextEditGeometry
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTextProcessor::BuildTextEditGeometry(LTextEditState& rState, const FFontMetrics& FontMetrics, int PenX, int PenY, int PenPosition, bool bLineBreak, FArrayPOD<LTextGeometry>& rTextGeometry)
{
	const FTextEditParams* pTextEditParams = rState.m_pParams;

	// Caret
	if (pTextEditParams->m_bPaintCaret && pTextEditParams->m_CaretPosition == PenPosition)
	{
		rTextGeometry.Expand(1);
		LTextGeometry& rCaretGeometry = rTextGeometry.GetLast();

		rCaretGeometry.m_Type = GEOMETRY_CARET;
		rCaretGeometry.m_Min = ivec2(PenX + 0, PenY - FontMetrics.m_VisualAscender - 2);
		rCaretGeometry.m_Max = ivec2(PenX + 1, PenY - FontMetrics.m_Descender);
	}

	// Selection
	if (pTextEditParams->m_bPaintSelection)
	{
		int SelectionStart = FMin(pTextEditParams->m_CaretPosition, pTextEditParams->m_SelectionPosition);
		int SelectionEnd = FMax(pTextEditParams->m_CaretPosition, pTextEditParams->m_SelectionPosition);

		if (rState.m_SelectionState == SELECTION_NOT_STARTED && PenPosition == SelectionStart ||
			rState.m_SelectionState == SELECTION_START_ON_NEXT_LINE && !bLineBreak)
		{
			// Start selection, but never on line breaks
			if (bLineBreak)
				rState.m_SelectionState = SELECTION_START_ON_NEXT_LINE;
			else
				rState.m_SelectionState = SELECTION_STARTED;

			rState.m_SelectionStartX = PenX;
		}
		else if (rState.m_SelectionState == SELECTION_STARTED && (PenPosition == SelectionEnd || bLineBreak))
		{
			// Stop selection
			rTextGeometry.Expand(1);
			LTextGeometry& rCaretGeometry = rTextGeometry.GetLast();

			rCaretGeometry.m_Type = GEOMETRY_SELECTION;
			rCaretGeometry.m_Min = ivec2(rState.m_SelectionStartX, PenY - FontMetrics.m_VisualAscender - 2);
			rCaretGeometry.m_Max = ivec2(PenX, PenY - FontMetrics.m_Descender);

			// If this is a line break continue selection on next line
			if (bLineBreak && SelectionEnd > PenPosition + 1)
				rState.m_SelectionState = SELECTION_START_ON_NEXT_LINE;
			else
				rState.m_SelectionState = SELECTION_NOT_STARTED;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextBlockHeight
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FTextProcessor::GetTextBlockHeight(const FFontMetrics& FontMetrics, int nLines)
{
	return (nLines - 1)*FontMetrics.m_Height + FontMetrics.m_Ascender + FontMetrics.m_Descender;
}
