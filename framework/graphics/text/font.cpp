// ----------------------------------------------------------------
// File: font.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/stream/file.h>
#include <framework/base/container/string.h>
#include <framework/base/container/propertyutil.h>
#include <framework/base/container/propertymap.h>
#include <framework/graphics/util/color.h>
#include <framework/graphics/util/atlaspacker.h>
#include "font.h"

// FreeType 2
#include <framework/sdk/freetype/include/ft2build.h>
#ifdef F_PLATFORM_WINDOWS
#	undef FT_TYPES_H
#	define FT_TYPES_H "fttypes.h" // To avoid conflict with <fttypes.h> in Windows SDK
#endif
#include FT_FREETYPE_H

static FT_Library g_FTLibrary;
struct FFreeTypeInitializer
{
public:
	FFreeTypeInitializer()
	{
		F_VERIFY( FT_Init_FreeType(&g_FTLibrary) == 0 );
	}
	~FFreeTypeInitializer()
	{
		FT_Done_FreeType(g_FTLibrary);
	}
} g_FTInitializer;

#define FT_VERIFY(x) if (x) F_BREAKPOINT;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FTypeFacePrivateData
{
	FT_Face m_FTFace;
	FMemoryWriter m_Data;
};

uint16 FTypeFace::ms_NextUniqueId = 0;

// ----------------------------------------------------------------
// Function:	FTypeFace
// Description: N/A
// ----------------------------------------------------------------
FTypeFace::FTypeFace()
{
	m_pPrivateData = nullptr;
	m_UniqueId = ms_NextUniqueId++;
}

// ----------------------------------------------------------------
// Function:	~FTypeFace
// Description: N/A
// ----------------------------------------------------------------
FTypeFace::~FTypeFace()
{
	if (m_pPrivateData)
	{
		FT_Done_Face(m_pPrivateData->m_FTFace);
		delete m_pPrivateData;
	}
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool FTypeFace::Load(FInputStream& rStream)
{
	F_ASSERT2(m_pPrivateData == nullptr, "Type face already loaded");

	if (!rStream.IsReady())
		return false;

	m_pPrivateData = new FTypeFacePrivateData;
	m_pPrivateData->m_Data << rStream;

	if (FT_New_Memory_Face(g_FTLibrary, m_pPrivateData->m_Data.GetPtr(), (FT_Long)m_pPrivateData->m_Data.GetSize(), 0, &m_pPrivateData->m_FTFace))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	GetFont
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FFont> FTypeFace::GetFont(int Size) const
{
	uint32 Key = (m_UniqueId << 16) | Size;

	// Check if font is cached
	auto It = m_FontCache.Find(Key);
	if (It)
		return *It;

	// Add to the cache
	FSharedPtr<FFont> Font(new FFont(GetThis(), Size));
	//m_FontCache[Key] = Font; // Disabled until circular dependency is fixed
	return Font;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FFont
// Description: N/A
// ----------------------------------------------------------------
FFont::FFont(const FSharedPtr<FTypeFace>& TypeFace, int Size)  : m_TypeFace(TypeFace), m_Size(Size)
{
	const FT_Face FTFace = m_TypeFace->m_pPrivateData->m_FTFace;

	FT_VERIFY( FT_Set_Pixel_Sizes(FTFace, 0, m_Size) );

	// Work out a the "visual ascender" by testing with the height of O and X
	FGlyph VisualAscenderGlyph;

	LoadGlyph('O', VisualAscenderGlyph);
	m_Metrics.m_VisualAscender = VisualAscenderGlyph.m_Height;
	LoadGlyph('X', VisualAscenderGlyph);
	m_Metrics.m_VisualAscender = FMax(m_Metrics.m_VisualAscender, VisualAscenderGlyph.m_Height);

	m_Metrics.m_Height = int16(FTFace->size->metrics.height >> 6);
	m_Metrics.m_Ascender = int16(FTFace->size->metrics.ascender >> 6);
	m_Metrics.m_Descender = int16(FTFace->size->metrics.descender >> 6);
}

// ----------------------------------------------------------------
// Function:	LoadGlyph
// Description: N/A
// ----------------------------------------------------------------
bool FFont::LoadGlyph(uint32 Char, FGlyph& rGlyph) const
{
	const FT_Face FTFace = m_TypeFace->m_pPrivateData->m_FTFace;
	const uint32 iGlyph = FT_Get_Char_Index(FTFace, Char);

	FT_VERIFY( FT_Set_Pixel_Sizes(FTFace, 0, m_Size) );
	FT_VERIFY( FT_Load_Glyph(FTFace, iGlyph, FT_LOAD_RENDER) );

	const FT_Bitmap& FTBitmap = FTFace->glyph->bitmap;

	rGlyph.m_Pitch = FTBitmap.pitch;
	rGlyph.m_Width = FTBitmap.width;
	rGlyph.m_Height = FTBitmap.rows;
	rGlyph.m_pBitmap = FTBitmap.buffer;
	rGlyph.m_Offset.x = FTFace->glyph->bitmap_left;
	rGlyph.m_Offset.y = -FTFace->glyph->bitmap_top;
	rGlyph.m_AdvanceX = int16(FTFace->glyph->advance.x >> 6);

	return true;
}

// ----------------------------------------------------------------
// Function:	RasterString
// Description: N/A
// ----------------------------------------------------------------
bool FFont::RasterString(const FString& Str, FBitmap& rDest)
{
	F_BREAKPOINT;
	/*
	if (!CacheString(Str))
		return false;

	FFontGlyphInfo GlyphInfo;

	ivec2 ImageSize(0, 0);

	// Measure
	for (const char* pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphInfo(*pStr, Size, GlyphInfo);

		int GlyphWidth = GlyphInfo.m_MaxUV.x - GlyphInfo.m_MinUV.x;
		int GlyphHeight = GlyphInfo.m_MaxUV.y - GlyphInfo.m_MinUV.y;

		ImageSize.x += GlyphInfo.m_AdvanceX;
		ImageSize.y = FMax(ImageSize.y, GlyphHeight + GlyphInfo.m_Offset.y);
	}

	// Create image
	rDest.Create(FBitmap::FMT_GREY8, ImageSize.x, ImageSize.y);
	rDest.ClearToBlack();

	ivec2 GlyphPos(0, 0);

	for (const char* pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphInfo(*pStr, Size, GlyphInfo);

		m_CacheImage.Blit(rDest, GlyphInfo.m_MinUV, GlyphPos + GlyphInfo.m_Offset, GlyphInfo.m_MaxUV - GlyphInfo.m_MinUV);

		GlyphPos.x += GlyphInfo.m_AdvanceX;
	}
	*/
	return true;
}

// ----------------------------------------------------------------
// Function:	GetKerning
// Description: N/A
// ----------------------------------------------------------------
int FFont::GetKerning(uint32 iGlyphLeft, uint32 iGlyph) const
{
	FT_Vector Delta;
	FT_Get_Kerning(m_TypeFace->m_pPrivateData->m_FTFace, iGlyphLeft, iGlyph, FT_KERNING_DEFAULT, &Delta);
	return Delta.x >> 6;
}

// ----------------------------------------------------------------
// Function:	GetGlyphKey
// Description: N/A
// ----------------------------------------------------------------
uint64 FFont::GetGlyphKey(uint32 Char) const
{
	const uint64 Size = m_Size;
	const uint64 iGlyph = FT_Get_Char_Index(m_TypeFace->m_pPrivateData->m_FTFace, Char);
	const uint64 TypeFaceId = m_TypeFace->m_UniqueId;

	return (iGlyph << 32) | (TypeFaceId << 16) | Size;
}
