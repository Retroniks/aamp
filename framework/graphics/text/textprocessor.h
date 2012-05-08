// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: textprocessor.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/math/rect.h>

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextProcessor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTextProcessor
{
public:
	struct LIntermediateGlyphData
	{
		ivec2 m_Min;
		ivec2 m_Max;
		ivec2 m_MinUV;
		ivec2 m_MaxUV;
	};

	//
	static ivec2 Build(const FRect<int>& LayoutRect, const FString& Text, FFont* pFont, int FontSize, int TextStyle, FArrayPOD<LIntermediateGlyphData>& rIntermediateGlyphData);
	// Returns the dimensions of the specified text string printed with the specified font and font size
	static ivec2 Measure(const FString& Text, FFont* pFont, int FontSize);

private:
	static ivec2 InteralProcess(const FString& Text, FFont* pFont, int FontSize, int TextStyle, const FRect<int>* pLayoutRect, FArrayPOD<LIntermediateGlyphData>* pIntermediateGlyphData);
};
