// ----------------------------------------------------------------
// File: textprocessor.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/font.h>
#include <framework/graphics/text/glyphcache.h>
#include <framework/base/text/textencoding.h>
#include "textprocessor.h"

// Styles that BuildGeometry can draw from a cached string image
static constexpr int CACHED_STYLES = F_TEXTSTYLE_CACHE | F_TEXTSTYLE_DROPSHADOW | F_TEXTSTYLE_OUTLINE | F_TEXTSTYLE_ALIGN_H_RIGHT | F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_BOTTOM | F_TEXTSTYLE_ALIGN_V_CENTER;

// ----------------------------------------------------------------
// Function:	Measure
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FTextProcessor::Measure(const FStringView& Text, const FFont* pFont, int TextStyle, const ivec2* pLayoutSize)
{
	F_ASSERT(pFont != nullptr);

	if (pLayoutSize)
	{
		const FRect<int> LayoutRect = FRect<int>::SizeConstruct(*pLayoutSize);
		return InternalProcess(Text, pFont, TextStyle, &LayoutRect, nullptr, nullptr);
	}
	else
	{
		return InternalProcess(Text, pFont, TextStyle, nullptr, nullptr, nullptr);
	}
}

// ----------------------------------------------------------------
// Function:	BuildGeometry
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FTextProcessor::BuildGeometry(const FRect<int>& LayoutRect, const FStringView& Text, const FFont* pFont, const int TextStyle, FArray<LTextGeometry>& rTextGeometry, const FTextEditParams* pTextEditParams)
{
	F_ASSERT(pFont != nullptr);

	if ((TextStyle & F_TEXTSTYLE_CACHE) && !(TextStyle & ~CACHED_STYLES) && pTextEditParams == nullptr)
	{
		// Left aligned text wider than the layout is drawn as glyphs, which ignores the glyphs past the right edge
		const FCachedGlyph* pGlyph = m_pGlyphCache->CacheText(pFont, Text);
		const bool bAlignedH = (TextStyle & (F_TEXTSTYLE_ALIGN_H_RIGHT | F_TEXTSTYLE_ALIGN_H_CENTER)) != 0;
		if (pGlyph != nullptr && (bAlignedH || int(pGlyph->m_AdvanceX) <= LayoutRect.GetWidth()))
		{
			// The advance of a cached string is its measured width and it has one line
			const FFontMetrics& Metrics = pFont->GetMetrics();
			const ivec2 Measure(int(pGlyph->m_AdvanceX), Metrics.m_Height);
			const ivec2 Dimensions = pGlyph->GetDimensions();

			rTextGeometry.Clear();

			if (Dimensions.x > 0 && Dimensions.y > 0)
			{
				const int Height = Metrics.m_Ascender + Metrics.m_Descender;

				ivec2 Position = LayoutRect.GetTopLeftPosition() + ivec2(pGlyph->m_Offset);
				if (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER)
					Position.x += (LayoutRect.GetWidth() - Measure.x) / 2;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT)
					Position.x += LayoutRect.GetWidth() - Measure.x;
				if (TextStyle & F_TEXTSTYLE_ALIGN_V_CENTER)
					Position.y += (LayoutRect.GetHeight() - Height) / 2;
				else if (TextStyle & F_TEXTSTYLE_ALIGN_V_BOTTOM)
					Position.y += LayoutRect.GetHeight() - Height;

				rTextGeometry.SetNum(1);
				LTextGeometry& rGeometry = rTextGeometry[0];
				rGeometry.m_Type = GEOMETRY_GLYPH;
				rGeometry.m_Min = FVector2<int16>(Position);
				rGeometry.m_Max = FVector2<int16>(Position + Dimensions);
				rGeometry.m_MinUV = pGlyph->m_MinUV;
				rGeometry.m_MaxUV = pGlyph->m_MaxUV;
			}

			return Measure;
		}
	}

	return InternalProcess(Text, pFont, TextStyle, &LayoutRect, &rTextGeometry, pTextEditParams);
}

// ----------------------------------------------------------------
// Function:	InternalProcess
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FTextProcessor::InternalProcess(const FStringView& Text, const FFont* pFont, const int TextStyle, const FRect<int>* pLayoutRect, FArray<LTextGeometry>* pTextGeometry, const FTextEditParams* pTextEditParams, LHitTestRequest* pHitTest)
{
	F_ASSERT(pFont != nullptr);
	F_ASSERT_MSG(m_pGlyphCache, "Not initialized properly");

	const FFontMetrics& FontMetrics = pFont->GetMetrics();
	LTextEditState TextEditState(pTextEditParams);

	if (pTextGeometry)
	{
		pTextGeometry->Clear();
		pTextGeometry->Reserve(Text.GetLength());
	}

	const bool bWordWrap = (TextStyle & F_TEXTSTYLE_WORDWRAP) != 0;
	const bool bAlignHRight = (TextStyle & F_TEXTSTYLE_ALIGN_H_RIGHT) != 0;
	const bool bAlignHCenter = (TextStyle & F_TEXTSTYLE_ALIGN_H_CENTER) != 0;
	const bool bAlignVBottom = (TextStyle & F_TEXTSTYLE_ALIGN_V_BOTTOM) != 0;
	const bool bAlignVCenter = (TextStyle & F_TEXTSTYLE_ALIGN_V_CENTER) != 0;

	float32 PenX = 0.0f;
	int PenY = 0;
	int nLines = 0;
	int CaretX = -1;
	int TextOffsetH = 0;
	int iFirstLineGlyphData = 0;
	int iFirstLineCaretPosition = 0;
	int LineWidth = 0;
	int TextBlockWidth = 0;
	bool bIgnoreLine = false;
	bool bIgnoreWordWrapGlyphs = false;
	bool bPastCaretLine = false;
	uint32 PreviousGlyphCode = 0;

	const int nGlyphCodes = Text.GetLength();
	const char* pGlyphCodes = Text.GetPtr();

	for (int PenPosition = 0; PenPosition <= nGlyphCodes; )
	{
		uint32 GlyphCode;
		int ByteCount;
		if (PenPosition < nGlyphCodes)
		{
			ByteCount = FTextEncoding::DecodeUtf8Codepoint(pGlyphCodes + PenPosition, GlyphCode);
		}
		else
		{
			GlyphCode = 0;
			ByteCount = 1;
		}

		const float32 PreviousPenX = PenX;

		bool bLineBreak = GlyphCode == '\n';
		bool bTerminator = GlyphCode == 0;

		switch (GlyphCode)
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
				// Check if we should ignore this glpth becase of an earlier word-wrap
				if (bIgnoreWordWrapGlyphs && IsWordWrapGlyph(GlyphCode))
					break;
				else
					bIgnoreWordWrapGlyphs = false;

				// Handle glyph
				if (GlyphCode == '\t')
				{
					// A tab moves the pen to the next tab stop and draws nothing
					PenX = GetNextTabStop(pFont, PenX);
					LineWidth = FMax(LineWidth, FMath::RoundToInt32(PenX));
					PreviousGlyphCode = 0;
				}
				else
				{
					// Select the sub-pixel phase from the fractional part of the pen position
					const int SubpixelPhase = pFont->GetSubpixelPhase(PenX);
					const FCachedGlyph& GlyphData = m_pGlyphCache->CacheGlyph(pFont, GlyphCode, SubpixelPhase);

					// Construct glyph quad. Floor PenX so the fractional part baked into the phase-shifted bitmap is expressed correctly relative to the pixel grid
					const int Kerning = PreviousGlyphCode ? pFont->GetKerning(PreviousGlyphCode, GlyphCode) : 0;
					const ivec2 QuadMin = ivec2(int(PenX) + Kerning + GlyphData.m_Offset.x, PenY + GlyphData.m_Offset.y);
					const ivec2 QuadMax = QuadMin + ivec2(GlyphData.m_MaxUV - GlyphData.m_MinUV);

					// Glyphs without a bitmap such as space only advance the pen
					const bool bHasBitmap = GlyphData.m_MaxUV.x != GlyphData.m_MinUV.x && GlyphData.m_MaxUV.y != GlyphData.m_MinUV.y;

					if (pTextGeometry && bHasBitmap)
					{
						pTextGeometry->Expand(1);
						LTextGeometry& rTextGeometry = pTextGeometry->GetLast();

						rTextGeometry.m_Min = FVector2<int16>(QuadMin);
						rTextGeometry.m_Max = FVector2<int16>(QuadMax);
						rTextGeometry.m_MinUV = FVector2<int16>(GlyphData.m_MinUV);
						rTextGeometry.m_MaxUV = FVector2<int16>(GlyphData.m_MaxUV);
					}

					PenX += GlyphData.m_AdvanceX;
					LineWidth = FMax(LineWidth, FMath::RoundToInt32(PenX));
					PreviousGlyphCode = GlyphCode;
				}

				// Handle layout rect line breaks etc
				if (pLayoutRect)
				{
					const bool bCanIgnoreLine = !bAlignHRight && !bAlignHCenter && (pTextEditParams == nullptr || bPastCaretLine);
					if (bCanIgnoreLine && int(PenX) + TextOffsetH >= pLayoutRect->GetWidth())
						bIgnoreLine = true;

					// Word-wrapping
					if (bWordWrap)
					{
						const float32 RemainingLayoutWidth = float32(pLayoutRect->GetWidth() - TextOffsetH) - PenX;
						if (CheckWordWrap(pFont, pGlyphCodes + PenPosition + 1, pGlyphCodes + nGlyphCodes, RemainingLayoutWidth, PenX))
						{
							// Line break
							bLineBreak = true;
							// Ignore leading word-wrap glyphs (such as space)
							bIgnoreWordWrapGlyphs = true;
						}
					}
				}
			}
		}

		// Build text edit geometry (caret and selection)
		if (pTextEditParams && pTextGeometry)
			BuildTextEditGeometry(TextEditState, FontMetrics, FMath::RoundToInt32(PreviousPenX), FMath::RoundToInt32(PenX), PenY, PenPosition, bLineBreak, *pTextGeometry);

		if (pTextEditParams && pTextEditParams->m_CaretPosition == PenPosition)
			CaretX = FMath::RoundToInt32(PenX);

		// Record caret screen position for hit-testing
		if (pHitTest)
			pHitTest->m_CaretScreenPositions.PushBack(ivec2(FMath::RoundToInt32(PreviousPenX), PenY));

		// Move the pen to the next line on a line break
		if (bLineBreak)
		{
			PenX = 0.0f;
			PenY += FontMetrics.m_Height + FontMetrics.m_LineSpacing;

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
			if (pLayoutRect && !bWordWrap && CaretX != -1)
			{
				const int LayoutWidth = pLayoutRect->GetWidth();
				if (LineWidth > LayoutWidth)
					TextOffsetH -= FClamp(CaretX - LayoutWidth/2, 0, LineWidth - LayoutWidth);
			}

			// Align line horizontally
			if (pLayoutRect && pTextGeometry)
			{
				const int nTextGeometry = pTextGeometry->GetNum();
				int HorizontalOffset = 0;

				if (bAlignHCenter)
					HorizontalOffset = (pLayoutRect->GetWidth() - LineWidth) / 2;
				else if (bAlignHRight)
					HorizontalOffset = pLayoutRect->GetWidth() - LineWidth;

				if (HorizontalOffset)
				{
					for (int j = iFirstLineGlyphData; j < nTextGeometry; j++)
					{
						LTextGeometry& rTextGeometry = (*pTextGeometry)[j];
						rTextGeometry.m_Min[0] += int16(HorizontalOffset);
						rTextGeometry.m_Max[0] += int16(HorizontalOffset);
					}
				}

				iFirstLineGlyphData = nTextGeometry;
			}

			// Align line horizontally for hit-test positions
			if (pLayoutRect && pHitTest)
			{
				int HorizontalOffset = 0;

				if (bAlignHCenter)
					HorizontalOffset = (pLayoutRect->GetWidth() - LineWidth) / 2;
				else if (bAlignHRight)
					HorizontalOffset = pLayoutRect->GetWidth() - LineWidth;

				const int nCaretPositions = pHitTest->m_CaretScreenPositions.GetNum();

				if (HorizontalOffset)
				{
					for (int j = iFirstLineCaretPosition; j < nCaretPositions; j++)
						pHitTest->m_CaretScreenPositions[j].x += HorizontalOffset;
				}

				iFirstLineCaretPosition = nCaretPositions;
			}

			CaretX = -1;
			LineWidth = 0;
			PreviousGlyphCode = 0;
			bIgnoreLine = false;
			nLines++;

			// Early exit for hit-testing once we have passed the clicked line
			if (pHitTest && pHitTest->m_HitTestMaxY >= 0 && !bAlignVCenter && !bAlignVBottom && PenY > pHitTest->m_HitTestMaxY)
				break;

			// Abort if we have went passed the layout rect, but not if we are measuring
			if (pTextGeometry && pLayoutRect && PenY > pLayoutRect->GetHeight())
				break;

			// Abort on null termination
			if (bTerminator)
				break;
		}

		PenPosition += ByteCount;
	}

	// TODO: Explain this
	int TextBlockHeight = (nLines - 1) * (FontMetrics.m_Height + FontMetrics.m_LineSpacing) + FontMetrics.m_Ascender + FontMetrics.m_Descender;

	// Align text piece
	if (pLayoutRect && pTextGeometry)
	{
		const int nTextGeometry = pTextGeometry->GetNum();
		if (nTextGeometry > 0)
		{
			FVector2<int16> Offset(pLayoutRect->GetTopLeftPosition());
			Offset.x += int16(TextOffsetH);
			Offset.y += FontMetrics.m_VisualAscender;

			if (bAlignVCenter || bAlignVBottom)
			{
				if (bAlignVCenter)
					Offset.y += int16((pLayoutRect->GetHeight() - TextBlockHeight) / 2);
				else if (bAlignVBottom)
					Offset.y += int16(pLayoutRect->GetHeight() - TextBlockHeight);
			}

			for (int i = 0; i < nTextGeometry; i++)
			{
				LTextGeometry& rTextGeometry = (*pTextGeometry)[i];
				rTextGeometry.m_Min += Offset;
				rTextGeometry.m_Max += Offset;
			}
		}
	}

	// Apply screen offset to hit-test caret positions
	if (pLayoutRect && pHitTest)
	{
		const int nCaretPositions = pHitTest->m_CaretScreenPositions.GetNum();
		if (nCaretPositions > 0)
		{
			ivec2 HitTestOffset = pLayoutRect->GetTopLeftPosition();
			HitTestOffset.x += TextOffsetH;
			HitTestOffset.y += FontMetrics.m_VisualAscender;

			if (bAlignVCenter)
				HitTestOffset.y += (pLayoutRect->GetHeight() - TextBlockHeight) / 2;
			else if (bAlignVBottom)
				HitTestOffset.y += pLayoutRect->GetHeight() - TextBlockHeight;

			for (int i = 0; i < nCaretPositions; i++)
				pHitTest->m_CaretScreenPositions[i] += HitTestOffset;
		}
	}

	TextBlockHeight = nLines * FontMetrics.m_Height + FMax(nLines - 1, 0) * FontMetrics.m_LineSpacing;

	if (pLayoutRect && bWordWrap)
		F_ASSERT(TextBlockWidth <= pLayoutRect->GetWidth());

	return ivec2(TextBlockWidth, TextBlockHeight);
}

// ----------------------------------------------------------------
// Function:	HitTest
// Description:	N/A
// ----------------------------------------------------------------
int FTextProcessor::HitTest(const FRect<int>& LayoutRect, const FStringView& Text, const FFont* pFont, int TextStyle, int CaretPosition, ivec2 PixelPos)
{
	F_ASSERT(pFont != nullptr);

	const FFontMetrics& FontMetrics = pFont->GetMetrics();

	FTextEditParams TextEditParams;
	TextEditParams.m_bPaintCaret = false;
	TextEditParams.m_bPaintSelection = false;
	TextEditParams.m_CaretPosition = CaretPosition;
	TextEditParams.m_SelectionPosition = CaretPosition;
	TextEditParams.m_SelectionColor = FColor32();

	LHitTestRequest HitTestReq;
	HitTestReq.m_HitTestMaxY = PixelPos.y - LayoutRect.GetTop() - FontMetrics.m_VisualAscender;

	InternalProcess(Text, pFont, TextStyle, &LayoutRect, nullptr, &TextEditParams, &HitTestReq);

	const int nPositions = HitTestReq.m_CaretScreenPositions.GetNum();
	if (nPositions == 0)
		return 0;

	// Find the line whose Y is closest to PixelPos.y
	int BestLineY = HitTestReq.m_CaretScreenPositions[0].y;
	int BestLineDist = FMath::Abs(BestLineY - PixelPos.y);

	for (int i = 1; i < nPositions; i++)
	{
		const int Dist = FMath::Abs(HitTestReq.m_CaretScreenPositions[i].y - PixelPos.y);
		if (Dist < BestLineDist)
		{
			BestLineDist = Dist;
			BestLineY = HitTestReq.m_CaretScreenPositions[i].y;
		}
	}

	// Find the closest X on that line
	int BestIndex = 0;
	int BestXDist = -1;

	for (int i = 0; i < nPositions; i++)
	{
		if (HitTestReq.m_CaretScreenPositions[i].y != BestLineY)
			continue;

		const int Dist = FMath::Abs(HitTestReq.m_CaretScreenPositions[i].x - PixelPos.x);
		if (BestXDist < 0 || Dist < BestXDist)
		{
			BestXDist = Dist;
			BestIndex = i;
		}
	}

	return BestIndex;
}

// ----------------------------------------------------------------
// Function:	BuildTextEditGeometry
// Description:	N/A
// ----------------------------------------------------------------
void FTextProcessor::BuildTextEditGeometry(LTextEditState& rState, const FFontMetrics& FontMetrics, int LeftPenX, int /*RightPenX*/, int PenY, int PenPosition, bool bLineBreak, FArray<LTextGeometry>& rTextGeometry)
{
	const FTextEditParams* pTextEditParams = rState.m_pParams;

	// Caret
	if (pTextEditParams->m_bPaintCaret && pTextEditParams->m_CaretPosition == PenPosition)
	{
		rTextGeometry.Expand(1);
		LTextGeometry& rCaretGeometry = rTextGeometry.GetLast();

		rCaretGeometry.m_Type = GEOMETRY_CARET;
		rCaretGeometry.m_Min = FVector2<int16>(int16(LeftPenX + 0), int16(PenY - FontMetrics.m_CaretAscender));
		rCaretGeometry.m_Max = FVector2<int16>(int16(LeftPenX + 1), int16(PenY - FontMetrics.m_CaretDescender));
	}

	// Selection
	if (pTextEditParams->m_bPaintSelection)
	{
		const int SelectionStart = FMin(pTextEditParams->m_CaretPosition, pTextEditParams->m_SelectionPosition);
		const int SelectionEnd = FMax(pTextEditParams->m_CaretPosition, pTextEditParams->m_SelectionPosition);

		if ((rState.m_SelectionState == SELECTION_NOT_STARTED && PenPosition == SelectionStart) ||
			(rState.m_SelectionState == SELECTION_START_ON_NEXT_LINE && !bLineBreak))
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
			LTextGeometry& rSelectionGeometry = rTextGeometry.GetLast();

			rSelectionGeometry.m_Type = GEOMETRY_SELECTION;
			rSelectionGeometry.m_Min = FVector2<int16>(int16(rState.m_SelectionStartX), int16(PenY - FontMetrics.m_CaretAscender));
			rSelectionGeometry.m_Max = FVector2<int16>(int16(LeftPenX), int16(PenY - FontMetrics.m_CaretDescender));

			// If this is a line break continue selection on next line
			if (bLineBreak && SelectionEnd > PenPosition + 1)
				rState.m_SelectionState = SELECTION_START_ON_NEXT_LINE;
			else
				rState.m_SelectionState = SELECTION_NOT_STARTED;
		}
	}
}

// ----------------------------------------------------------------
// Function:	CheckWordWrap
// Description:	N/A
// ----------------------------------------------------------------
bool FTextProcessor::CheckWordWrap(const FFont* pFont, const char* pRemainingGlyphCodes, const char* pEnd, float32 RemainingLayoutWidth, float32 PenX)
{
	// The text is not necessarily null terminated
	if (pRemainingGlyphCodes >= pEnd)
		return false;

	uint32 FirstGlyph;
	FTextEncoding::DecodeUtf8Codepoint(pRemainingGlyphCodes, FirstGlyph);

	if (IsWordWrapGlyph(FirstGlyph))
	{
		// We begin at a separator
		const float32 AdvanceX = FirstGlyph == '\t'
			? GetNextTabStop(pFont, PenX) - PenX
			: m_pGlyphCache->CacheGlyph(pFont, FirstGlyph, 0).m_AdvanceX;

		return AdvanceX >= RemainingLayoutWidth;
	}

	while (pRemainingGlyphCodes < pEnd && *pRemainingGlyphCodes)
	{
		uint32 GlyphCode;
		const int ByteCount = FTextEncoding::DecodeUtf8Codepoint(pRemainingGlyphCodes, GlyphCode);
		pRemainingGlyphCodes += ByteCount;

		switch (GlyphCode)
		{
			// Ignore
		case '\r':
		case '\a':
			break;
			// If we hit any of these, then no
		case '\n':
			return false;
			// Character
		default:
			{
				if (IsWordWrapGlyph(GlyphCode))
					return false;

				const FCachedGlyph& GlyphData = m_pGlyphCache->CacheGlyph(pFont, GlyphCode, 0);
				RemainingLayoutWidth -= GlyphData.m_AdvanceX;
				if (RemainingLayoutWidth <= 0)
					return true;
			}
		}
	};

	return false;
}

// ----------------------------------------------------------------
// Function:	GetNextTabStop
// Description:	N/A
// ----------------------------------------------------------------
float32 FTextProcessor::GetNextTabStop(const FFont* pFont, float32 PenX) const
{
	const FCachedGlyph& SpaceGlyph = m_pGlyphCache->CacheGlyph(pFont, ' ', 0);
	const float32 TabWidth = SpaceGlyph.m_AdvanceX * float32(F_TEXT_TAB_SIZE);
	if (TabWidth <= 0.0f)
		return PenX;

	return (FMath::Floor(PenX / TabWidth) + 1.0f) * TabWidth;
}

// ----------------------------------------------------------------
// Function:	IsWordWrapGlyph
// Description:	N/A
// ----------------------------------------------------------------
bool FTextProcessor::IsWordWrapGlyph(uint32 GlyphCode) const
{
	return GlyphCode == ' ' || GlyphCode == '\t';
}
