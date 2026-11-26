// ----------------------------------------------------------------
// File: unittest_font.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/graphics/text/font.h>
#include "unittest.h"

constexpr char BITMAP_FONT[] = R"(STARTFONT 2.1
FONT -test-fixed-medium-r-normal--10-100-72-72-p-30-iso10646-1
SIZE 10 72 72
FONTBOUNDINGBOX 3 10 0 -2
STARTPROPERTIES 5
FONT_ASCENT 8
FONT_DESCENT 2
DEFAULT_CHAR 72
CHARSET_REGISTRY "ISO10646"
CHARSET_ENCODING "1"
ENDPROPERTIES
CHARS 3
STARTCHAR space
ENCODING 32
SWIDTH 300 0
DWIDTH 3 0
BBX 0 0 0 0
BITMAP
ENDCHAR
STARTCHAR H
ENCODING 72
SWIDTH 500 0
DWIDTH 5 0
BBX 3 3 1 4
BITMAP
A0
E0
A0
ENDCHAR
STARTCHAR j
ENCODING 106
SWIDTH 400 0
DWIDTH 4 0
BBX 3 3 -1 -2
BITMAP
20
20
C0
ENDCHAR
ENDFONT
)";

constexpr char GRAY_FONT[] = R"(STARTFONT 2.3
FONT -test-fixed-medium-r-normal--10-100-72-72-p-30-iso10646-1
SIZE 10 72 72 8
FONTBOUNDINGBOX 3 10 0 0
STARTPROPERTIES 5
FONT_ASCENT 10
FONT_DESCENT 0
DEFAULT_CHAR 72
CHARSET_REGISTRY "ISO10646"
CHARSET_ENCODING "1"
ENDPROPERTIES
CHARS 1
STARTCHAR H
ENCODING 72
SWIDTH 500 0
DWIDTH 5 0
BBX 3 1 0 0
BITMAP
4080FF
ENDCHAR
ENDFONT
)";

// ----------------------------------------------------------------
// Function:	FUnitTest_BitmapFont
// Description:	Check native and enlarged metrics and exact pixel coverage
// ----------------------------------------------------------------
static int FUnitTest_BitmapFont()
{
	FSharedPtr<FTypeFace> Face = FClassFactory::Create<FTypeFace>();
	FMemoryReader Reader(BITMAP_FONT, sizeof(BITMAP_FONT) - 1);
	if (!Face->Load(Reader))
		return __LINE__;

	const int aRequests[] = { 10, 11, 13, 15, 20, 30, 1 };
	const int aScales[] = { 1, 1, 1, 2, 2, 3, 1 };
	for (FFontHinting Hinting : { FFontHinting::NONE, FFontHinting::NORMAL, FFontHinting::LIGHT })
	{
		FSharedPtr<FFont> Native = Face->GetFont(10, Hinting);
		for (int i = 0; i < int(sizeof(aRequests) / sizeof(aRequests[0])); ++i)
		{
			const int Scale = aScales[i];
			FSharedPtr<FFont> Font = Face->GetFont(aRequests[i], Hinting);
			if (Font->GetSize() != 10 * Scale || Font->GetSubpixelPhases() != 1 || Font->GetSubpixelPhase(0.75f) != 0)
				return __LINE__;
			const FFontMetrics& Metrics = Font->GetMetrics();
			if (Metrics.m_Height != 10 * Scale || Metrics.m_Ascender != 8 * Scale || Metrics.m_Descender != -2 * Scale ||
				Metrics.m_VisualAscender != 7 * Scale || Metrics.m_CaretAscender != 7 * Scale || Metrics.m_CaretDescender != -2 * Scale)
				return __LINE__;

			for (uint32 Char : { uint32('H'), uint32(0x10000) })
			{
				FGlyph Glyph;
				if (!Font->LoadGlyph(Char, Glyph, 0) || Glyph.m_Width != 3 * Scale || Glyph.m_Height != 3 * Scale ||
					Glyph.m_OffsetX != Scale || Glyph.m_OffsetY != -7 * Scale || Glyph.m_AdvanceX != 5 * Scale)
					return __LINE__;
				for (int y = 0; y < Glyph.m_Height; ++y)
				{
					for (int x = 0; x < Glyph.m_Width; ++x)
					{
						const uint8* pRow = Glyph.m_pBitmap + y * Glyph.m_Pitch;
						const int Pixel = Glyph.m_Format == FGlyph::FORMAT_MONO ? ((pRow[x >> 3] & (0x80 >> (x & 7))) ? 255 : 0) : pRow[x];
						const int Expected = x / Scale != 1 || y / Scale == 1 ? 255 : 0;
						if (Pixel != Expected)
							return __LINE__;
					}
				}
			}
			FGlyph Glyph;
			if (!Font->LoadGlyph('j', Glyph, 0) || Glyph.m_OffsetX != -Scale || Glyph.m_OffsetY != -Scale || Glyph.m_AdvanceX != 4 * Scale)
				return __LINE__;
			if (!Font->LoadGlyph(' ', Glyph, 0) || Glyph.m_Width != 0 || Glyph.m_Height != 0 || Glyph.m_AdvanceX != 3 * Scale)
				return __LINE__;
			if (!Native->LoadGlyph('H', Glyph, 0) || Glyph.m_Width != 3 || Glyph.m_AdvanceX != 5)
				return __LINE__;
			if (!Font->LoadGlyph('H', Glyph, 0) || Glyph.m_Width != 3 * Scale)
				return __LINE__;

			FSharedPtr<FFont> Equivalent = Face->GetFont(10 * Scale, Hinting);
			if (Font->GetCacheKey() != Equivalent->GetCacheKey() || Font->GetGlyphKey('H', 0) != Equivalent->GetGlyphKey('H', 0))
				return __LINE__;
			if (Scale > 1 && (Font->GetCacheKey() == Native->GetCacheKey() || Font->GetGlyphKey('H', 0) == Native->GetGlyphKey('H', 0)))
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("BitmapFont", nullptr, FUnitTest_BitmapFont);

// ----------------------------------------------------------------
// Function:	FUnitTest_GrayBitmapFont
// Description:	Keep grayscale coverage during integer enlargement
// ----------------------------------------------------------------
static int FUnitTest_GrayBitmapFont()
{
	FSharedPtr<FTypeFace> Face = FClassFactory::Create<FTypeFace>();
	FMemoryReader Reader(GRAY_FONT, sizeof(GRAY_FONT) - 1);
	if (!Face->Load(Reader))
		return __LINE__;

	FSharedPtr<FFont> Font = Face->GetFont(20);
	FGlyph Glyph;
	if (!Font->LoadGlyph('H', Glyph, 0) || Glyph.m_Format != FGlyph::FORMAT_GRAY || Glyph.m_Width != 6 || Glyph.m_Height != 2)
		return __LINE__;
	const uint8 aExpected[] = { 64, 64, 128, 128, 255, 255 };
	for (int y = 0; y < 2; ++y)
	{
		for (int x = 0; x < 6; ++x)
		{
			if (Glyph.m_pBitmap[y * Glyph.m_Pitch + x] != aExpected[x])
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("GrayBitmapFont", nullptr, FUnitTest_GrayBitmapFont);
