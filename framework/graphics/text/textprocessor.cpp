// ----------------------------------------------------------------
// File: textprocessor.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/font.h>
#include <framework/graphics/text/glyphcache.h>
#include "textprocessor.h"

// ----------------------------------------------------------------
// Function:	Measure
// Description: N/A
// ----------------------------------------------------------------
ivec2 FTextProcessor::Measure(const FString& Text, const FFont* pFont, int TextStyle, const ivec2* pLayoutSize)
{
	if (pLayoutSize)
	{
		FRect<int> LayoutRect = FRect<int>::SizeConstruct(*pLayoutSize);
		return InternalProcess(Text, pFont, TextStyle, &LayoutRect, nullptr, nullptr);
	}
	else
		return InternalProcess(Text, pFont, TextStyle, nullptr, nullptr, nullptr);
}

// ----------------------------------------------------------------
// Function:	BuildGeometry
// Description: N/A
// ----------------------------------------------------------------
ivec2 FTextProcessor::BuildGeometry(const FRect<int>& LayoutRect, const FString& Text, const FFont* pFont, const int TextStyle, FArrayPOD<LTextGeometry>& rTextGeometry, const FTextEditParams* pTextEditParams)
{
	return InternalProcess(Text, pFont, TextStyle, &LayoutRect, &rTextGeometry, pTextEditParams);
}

// ----------------------------------------------------------------
// Function:	InternalProcess
// Description: N/A
// ----------------------------------------------------------------
ivec2 FTextProcessor::InternalProcess(const FString& Text, const FFont* pFont, const int TextStyle, const FRect<int>* pLayoutRect, FArrayPOD<LTextGeometry>* pTextGeometry, const FTextEditParams* pTextEditParams)
{
	F_ASSERT2(m_pGlyphCache, "Not initialized properly");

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
	int CaretX = -1;
	int TextOffsetH = 0;
	int iFirstLineGlyphData = 0;
	int LineWidth = 0;
	int TextBlockWidth = 0;
	uint32 LeftSideGlyph = 0;
	bool bIgnoreLine = false;
	bool bPastCaretLine = false;

	const int Length = Text.GetLength();
	const char* pText = Text.GetPtr();

	for (int i = 0; i <= Length; i++)
	{
		const char Char = pText[i];
		const int PenPosition = nChars;
		const int PreviousPenX = PenX;

		bool bLineBreak = Char == '\n';
		bool bTerminator = Char == 0;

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
				const FCachedGlyph& CachedGlyph = m_pGlyphCache->CacheGlyph(pFont, Char);

				ivec2 QuadMin = ivec2(PenX, PenY) + ivec2(CachedGlyph.m_Offset);
				ivec2 QuadMax = QuadMin + ivec2(CachedGlyph.m_MaxUV - CachedGlyph.m_MinUV);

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

					rTextGeometry.m_Min = FVector2<int16>(QuadMin);
					rTextGeometry.m_Max = FVector2<int16>(QuadMax);
					rTextGeometry.m_MinUV = FVector2<int16>(CachedGlyph.m_MinUV);
					rTextGeometry.m_MaxUV = FVector2<int16>(CachedGlyph.m_MaxUV);
				}

				PenX += CachedGlyph.m_AdvanceX;
				LineWidth = FMax(LineWidth, QuadMax.x);

				if (pLayoutRect && PenX + TextOffsetH >= pLayoutRect->GetWidth())
				{
					const bool bCanSkipLine = pTextEditParams == nullptr || bPastCaretLine;

					if (TextStyle & F_TEXTSTYLE_WORDWRAP)
						bLineBreak = true;
					else if (bCanSkipLine && !(TextStyle & (F_TEXTSTYLE_ALIGN_H_RIGHT | F_TEXTSTYLE_ALIGN_H_CENTER)))
						bIgnoreLine = true;
				}

				LeftSideGlyph = Char;
			}
		}

		// Increase the number of characters processed
		nChars++;

		// Build text edit geometry (caret and selection)
		if (pTextEditParams && pTextGeometry)
		{
			BuildTextEditGeometry(TextEditState, FontMetrics, PreviousPenX, PenX, PenY, PenPosition, bLineBreak, *pTextGeometry);

			if (pTextEditParams->m_CaretPosition == PenPosition)
				CaretX = PenX;
		}

		// Move the pen to the next line on a line break
		if (bLineBreak)
		{
			PenX = 0;
			PenY += FontMetrics.m_Height;

			// If we have a caret position we are past the caret line
			if (CaretX != -1)
				bPastCaretLine = true;
		}

		// Enter this block on a new line or on the last character
		if (bLineBreak || bTerminator)
		{
			// Calculate the width of this line and update the max width of any line
			TextBlockWidth = FMax(TextBlockWidth, LineWidth);

			// If the caret is outside the right edge, move everything so to make the caret visible
			if (pLayoutRect && !(TextStyle & F_TEXTSTYLE_WORDWRAP) && CaretX != -1)
			{
				const int LayoutWidth = pLayoutRect->GetWidth();
				if (LineWidth > LayoutWidth)
					TextOffsetH -= FClamp(CaretX - LayoutWidth/2, 0, LineWidth - LayoutWidth);
			}

			// Align line horizontally
			if (pLayoutRect && pTextGeometry)
			{
				const int nTextGeometry = pTextGeometry->GetLength();
				int HorizontalOffset = 0;

				if (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER)
					HorizontalOffset = (pLayoutRect->GetWidth() - LineWidth) / 2;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT)
					HorizontalOffset = pLayoutRect->GetWidth() - LineWidth;

				if (HorizontalOffset)
				{
					for (int j = iFirstLineGlyphData; j < nTextGeometry; j++)
					{
						LTextGeometry& rTextGeometry = (*pTextGeometry)[j];
						rTextGeometry.m_Min[0] += HorizontalOffset;
						rTextGeometry.m_Max[0] += HorizontalOffset;
					}
				}

				iFirstLineGlyphData = nTextGeometry;
			}

			CaretX = -1;
			LineWidth = 0;
			LeftSideGlyph = 0;
			bIgnoreLine = false;
			nLines++;

			// Abort if we have went passed the layout rect
			if (pLayoutRect && PenY > pLayoutRect->GetHeight())
				break;
		}
	}

	// TODO: Explain this
	int TextBlockHeight = (nLines - 1) * FontMetrics.m_Height + FontMetrics.m_Ascender + FontMetrics.m_Descender;

	// Align text piece
	if (pLayoutRect && pTextGeometry)
	{
		int nTextGeometry = pTextGeometry->GetLength();
		if (nTextGeometry > 0)
		{
			FVector2<int16> Offset(pLayoutRect->GetTopLeftPosition());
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

	TextBlockHeight = nLines * FontMetrics.m_Height;

	if (pLayoutRect && (TextStyle & F_TEXTSTYLE_WORDWRAP))
		F_ASSERT(TextBlockWidth <= pLayoutRect->GetWidth());

	return ivec2(TextBlockWidth, TextBlockHeight);
}

// ----------------------------------------------------------------
// Function:	BuildTextEditGeometry
// Description: N/A
// ----------------------------------------------------------------
void FTextProcessor::BuildTextEditGeometry(LTextEditState& rState, const FFontMetrics& FontMetrics, int LeftPenX, int RightPenX, int PenY, int PenPosition, bool bLineBreak, FArrayPOD<LTextGeometry>& rTextGeometry)
{
	const FTextEditParams* pTextEditParams = rState.m_pParams;

	// Caret
	if (pTextEditParams->m_bPaintCaret && pTextEditParams->m_CaretPosition == PenPosition)
	{
		rTextGeometry.Expand(1);
		LTextGeometry& rCaretGeometry = rTextGeometry.GetLast();

		rCaretGeometry.m_Type = GEOMETRY_CARET;
		rCaretGeometry.m_Min = FVector2<int16>(LeftPenX + 0, PenY - FontMetrics.m_VisualAscender - 2);
		rCaretGeometry.m_Max = FVector2<int16>(LeftPenX + 1, PenY - FontMetrics.m_Descender);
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

			rState.m_SelectionStartX = LeftPenX;
		}
		else if (rState.m_SelectionState == SELECTION_STARTED && (PenPosition == SelectionEnd || bLineBreak))
		{
			// Stop selection
			rTextGeometry.Expand(1);
			LTextGeometry& rCaretGeometry = rTextGeometry.GetLast();

			rCaretGeometry.m_Type = GEOMETRY_SELECTION;
			rCaretGeometry.m_Min = FVector2<int16>(rState.m_SelectionStartX, PenY - FontMetrics.m_VisualAscender - 2);
			rCaretGeometry.m_Max = FVector2<int16>(RightPenX, PenY - FontMetrics.m_Descender);

			// If this is a line break continue selection on next line
			if (bLineBreak && SelectionEnd > PenPosition + 1)
				rState.m_SelectionState = SELECTION_START_ON_NEXT_LINE;
			else
				rState.m_SelectionState = SELECTION_NOT_STARTED;
		}
	}
}
