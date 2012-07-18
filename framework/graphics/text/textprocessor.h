// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: textprocessor.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/math/rect.h>
#include <framework/graphics/util/color.h>

enum FTextStyle
{
	F_TEXTSTYLE_ALIGN_H_RIGHT	= F_BIT(0),	// Text is aligned to the right inside of the layout rectangle
	F_TEXTSTYLE_ALIGN_H_CENTER	= F_BIT(1),	// Text is centered horizontally inside of the layout rectangle
	F_TEXTSTYLE_ALIGN_V_BOTTOM	= F_BIT(2),	// Text is aligned to the bottom inside of the layout rectangle
	F_TEXTSTYLE_ALIGN_V_CENTER	= F_BIT(3), // Text is centered horizontally inside of the layout rectangle
	F_TEXTSTYLE_WORDWRAP		= F_BIT(4), // Lines wider than the layout rectangle will continue on a new line
	F_TEXTSTYLE_OUTLINE			= F_BIT(5),
};

class FFont;
class FGlyphCache;
struct FFontMetrics;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextEditParams
// Description: Optional parameters for text rendering
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FTextEditParams
{
	// If true the typical blinking cursor will be painted at m_CursorPosition
	bool m_bPaintCursor;
	// If true the selected range of characters will be highlighted
	bool m_bPaintSelection;
	// Cursor position
	int32 m_CursorPosition;
	// Selection from this position to cursor
	int32 m_SelectionPosition;
	// Selection color
	FColor32 m_SelectionColor;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextProcessor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

public:
	enum LGeometryType
	{
		GEOMETRY_GLYPH,
		GEOMETRY_CURSOR,
		GEOMETRY_SELECTION,
	};

	struct LTextGeometry
	{
		LTextGeometry() : m_Type(GEOMETRY_GLYPH) { }

		FVector2<int16> m_Min;
		FVector2<int16> m_Max;
		FVector2<int16> m_MinUV;
		FVector2<int16> m_MaxUV;

		LGeometryType m_Type : 4;		
	};

	// Sets the glyph cache instance to use
	static void SetGlyphCache(FGlyphCache* pGlyphCache) { ms_pGlyphCache = pGlyphCache; }

	// Returns the dimensions of the specified text string with the specified font and flags
	static ivec2 Measure(const FString& Text, const FFont*);
	// Build glyph geometry of the specified text string with the specified font and flags
	static ivec2 BuildGeometry(const FRect<int>& LayoutRect, const FString& Text, const FFont*, int TextStyle, FArrayPOD<LTextGeometry>& rTextGeometry, const FTextEditParams* = 0x0);

private:
	//
	static ivec2 InteralProcess(const FString& Text, const FFont*, int TextStyle, const FRect<int>* pLayoutRect, FArrayPOD<LTextGeometry>* pTextGeometry, const FTextEditParams*);
	//
	static void BuildTextEditGeometry(LTextEditState&, const FFontMetrics&, int PenX, int PenY, int PenPosition, bool bLineBreak, FArrayPOD<LTextGeometry>& rTextGeometry);
	//
	static int GetTextBlockHeight(const FFontMetrics&, int nLines);

	static FGlyphCache* ms_pGlyphCache;
};
