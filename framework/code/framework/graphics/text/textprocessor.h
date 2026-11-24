// ----------------------------------------------------------------
// File: textprocessor.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/rect.h>
#include <framework/base/types/color.h>
#include <framework/base/container/array.h>
#include <framework/base/container/stringview.h>

class FFont;
class FGlyphCache;
struct FFontMetrics;

enum FTextStyle
{
	F_TEXTSTYLE_ALIGN_H_RIGHT	= F_BIT(0),	// Text is aligned to the right inside of the layout rectangle
	F_TEXTSTYLE_ALIGN_H_CENTER	= F_BIT(1),	// Text is centered horizontally inside of the layout rectangle
	F_TEXTSTYLE_ALIGN_V_BOTTOM	= F_BIT(2),	// Text is aligned to the bottom inside of the layout rectangle
	F_TEXTSTYLE_ALIGN_V_CENTER	= F_BIT(3),	// Text is centered horizontally inside of the layout rectangle
	F_TEXTSTYLE_WORDWRAP		= F_BIT(4),	// Lines wider than the layout rectangle will continue on a new line
	F_TEXTSTYLE_DROPSHADOW		= F_BIT(5),	// Text is painted a second time in black one pixel down and right, behind the text
	F_TEXTSTYLE_OUTLINE			= F_BIT(6),	// Text is painted in black one pixel around it, behind the text
	F_TEXTSTYLE_CACHE			= F_BIT(7),	// Cache short single-line strings as one atlas entry
};

// Number of space widths between tab stops
inline constexpr int F_TEXT_TAB_SIZE = 4;

// ----------------------------------------------------------------
// Class:		FTextEditParams
// Description:	Optional parameters for text rendering
// ----------------------------------------------------------------
struct FTextEditParams
{
	// If true the typical blinking caret will be painted at m_CaretPosition
	bool m_bPaintCaret;
	// If true the selected range of characters will be highlighted
	bool m_bPaintSelection;
	// Caret position
	int32 m_CaretPosition;
	// Selection from this position to caret
	int32 m_SelectionPosition;
	// Selection color
	FColor32 m_SelectionColor;
};

// ----------------------------------------------------------------
// Class:		FTextProcessor
// Description:	N/A
// ----------------------------------------------------------------
class FTextProcessor
{
	enum LSelectionState
	{
		SELECTION_NOT_STARTED,
		SELECTION_STARTED,
		SELECTION_START_ON_NEXT_LINE
	};

	struct LTextEditState
	{
		LTextEditState(const FTextEditParams* pTextEditParams) : m_pParams(pTextEditParams), m_SelectionState(SELECTION_NOT_STARTED) { }

		const FTextEditParams* m_pParams;
		LSelectionState m_SelectionState;
		int m_SelectionStartX;
	};

	struct LHitTestRequest
	{
		FArray<ivec2> m_CaretScreenPositions;
		int m_HitTestMaxY = -1; // Early-exit hint
	};

public:
	enum LGeometryType
	{
		GEOMETRY_GLYPH,
		GEOMETRY_CARET,
		GEOMETRY_SELECTION,
	};

	struct LTextGeometry
	{
		LTextGeometry() : m_Type(GEOMETRY_GLYPH) { }

		FVector2<int16> m_Min;
		FVector2<int16> m_Max;
		FVector2<int16> m_MinUV;
		FVector2<int16> m_MaxUV;

		LGeometryType m_Type;
	};

	FTextProcessor() : m_pGlyphCache(nullptr) { }
	~FTextProcessor() { }

	// Initialize
	void Initialize(FGlyphCache* pGlyphCache) { m_pGlyphCache = pGlyphCache; }

	// Returns the dimensions of the specified text string with the specified font and flags
	ivec2 Measure(const FStringView& Text, const FFont*, int TextStyle, const ivec2* pLayoutSize = nullptr);
	// Build glyph geometry of the specified text string with the specified font and flags
	ivec2 BuildGeometry(const FRect<int>& LayoutRect, const FStringView& Text, const FFont*, int TextStyle, FArray<LTextGeometry>& rTextGeometry, const FTextEditParams* = nullptr);
	// Returns the caret index nearest to the specified screen position
	int HitTest(const FRect<int>& LayoutRect, const FStringView& Text, const FFont*, int TextStyle, int CaretPosition, ivec2 PixelPos);

private:
	// Used by Measure and BuildGeometry
	ivec2 InternalProcess(const FStringView& Text, const FFont*, int TextStyle, const FRect<int>* pLayoutRect, FArray<LTextGeometry>* pTextGeometry, const FTextEditParams*, LHitTestRequest* = nullptr);
	// Build geometry for text editing graphics
	void BuildTextEditGeometry(LTextEditState&, const FFontMetrics&, int LeftPenX, int RightPenX, int PenY, int PenPosition, bool bLineBreak, FArray<LTextGeometry>& rTextGeometry);
	// Returns true if a line break is necessary for word-wrapping
	bool CheckWordWrap(const FFont*, const char* pRemainingGlyphCodes, const char* pEnd, float32 RemainingLayoutWidth, float32 PenX);
	// Returns the pen position of the first tab stop after the specified pen position
	float32 GetNextTabStop(const FFont*, float32 PenX) const;
	// Returns true if the glyph can be followed by a line break
	bool IsWordWrapGlyph(uint32 GlyphCode) const;

private:
	FGlyphCache* m_pGlyphCache;
};
