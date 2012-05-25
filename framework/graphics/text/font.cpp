// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/propertyutil.h>
#include <framework/base/adt/propertytree.h>
#include <framework/graphics/util/color.h>
#include <framework/graphics/util/atlaspacker.h>
#include "font.h"

// FreeType 2
#include <framework/sdk/freetype/include/ft2build.h>
#include FT_FREETYPE_H

static FT_Library g_FTLibrary;
struct FFreeTypeInitializer
{
public:
	FFreeTypeInitializer()
	{
		int Error = FT_Init_FreeType(&g_FTLibrary);
		F_ASSERT2(!Error, "FreeType initialization failed");
	}

	~FFreeTypeInitializer()
	{
		FT_Done_FreeType(g_FTLibrary);
	}
} g_FTInitializer;

#define FT_VERIFY(x) if (x) F_BREAKPOINT;

/*
// Include stb_truetype API
#define STB_TRUETYPE_IMPLEMENTATION
#define stbtt_int8		int8
#define stbtt_uint8		uint8
#define stbtt_int16		int16
#define stbtt_uint16	uint16
#define stbtt_int32		int32
#define stbtt_uint32	uint32
#include <sdk/stb_truetype/stb_truetype.h>
*/

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FFontContainer
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FFontContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FFontContainer::FFontContainer()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FFontContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FFontContainer::~FFontContainer()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFontContainer::Clear()
{
	for (int i = m_Fonts.GetLength(); i--;)
		delete m_Fonts[i];

	m_Fonts.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Add
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFontContainer::Add(const FString& Filename)
{
	FBlockFileReader Reader(Filename);
	return Add(Reader);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Add
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFontContainer::Add(FInputStream& rStream)
{
	FFont* pFont;

	//// Not nice...
	//if (rStream.GetFormatHash() == FHash32("ttf"))
		pFont = FNew FFreeTypeFont;
	//else
	//	pFont = FNew FBitmapFont;

	pFont->Load(rStream);
	m_Fonts.PushBack(pFont);
}

#if 0
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FBitmapFont
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FBitmapFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FBitmapFont::FBitmapFont()
{
	m_CharWidth = m_CharHeight = 0;
	m_bReady = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FBitmapFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FBitmapFont::~FBitmapFont()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FBitmapFont::Load(FInputStream& rStream)
{
	Clear();

	FPropertyTreeHashKey Properties;

	if (!FPropertyUtil::LoadText(rStream, Properties))
		return false;

	FString TextureFilename;

	// Read properties
	Properties.GetValue("TEXTURE", TextureFilename);
	Properties.GetValue("SPACING", m_Spacing);
	Properties.GetValue("OFFSET", m_Offset);

	// Read texture
	m_Texture.Reset(FNew FTexture);
	m_Texture->Create(TextureFilename, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_NONE);

//	if (m_Texture->GetWidth() % m_CharWidth || m_Texture->GetHeight() % m_CharHeight)
//		return false;

	m_CharWidth = m_Texture->GetWidth() / 16;
	m_CharHeight = m_Texture->GetHeight() / 16;
	m_CharCountX = 16;
	m_CharCountY = 16;

	m_bReady = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FBitmapFont::Clear()
{
	m_Texture.Reset();
	m_bReady = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FBitmapFont::GetGlyphInfo(uint8 Glyph, int Size, FFontGlyphInfo& rInfo)
{
	rInfo.m_MinUV.x = m_CharWidth * (Glyph % m_CharCountX);
	rInfo.m_MinUV.y = m_CharHeight * (Glyph / m_CharCountY);
	rInfo.m_MaxUV.x = rInfo.m_MinUV.x + m_CharWidth;
	rInfo.m_MaxUV.y = rInfo.m_MinUV.y + m_CharHeight;
	rInfo.m_Offset = m_Offset;
	rInfo.m_AdvanceX = m_Spacing;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMetrics
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FBitmapFont::GetFontMetrics(int Size, FFontMetrics& rMetrics)
{
	rMetrics.m_Height = Size;
	rMetrics.m_Ascender = Size * 2/3;
	rMetrics.m_Descender = Size * 1/3;

	return true;
}
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FFreeTypeFont
//
struct FVectorFontPrivateData
{
	FT_Face m_FTFace;
};

struct { int w, h; } g_FontCacheSizes[] =
{
	{ 128, 128 },
	{ 256, 128 },
	{ 256, 256 },
	{ 512, 256 },
	{ 512, 512 },
	{ 1024, 512 },
	{ 1024, 1024 },
	{ 0, 0 },
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FFreeTypeFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FFreeTypeFont::FFreeTypeFont()
{
	m_Frame = 0;
	m_bDirty = false;
	m_iCacheSize = 0;
	m_pPrivateData = 0x0;

	m_CacheTexture.Reset(FNew FTexture);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FFreeTypeFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FFreeTypeFont::~FFreeTypeFont()
{
	if (m_pPrivateData)
	{
		FT_Done_Face(m_pPrivateData->m_FTFace);
		FDelete m_pPrivateData;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::Load(FInputStream& rStream)
{
	F_ASSERT2(m_pPrivateData == 0x0, "Font already loaded");

	if (!rStream.IsReady())
		return false;

	// Read data
	m_FontData << rStream;

	// Init font
	m_pPrivateData = FNew FVectorFontPrivateData;

	if (FT_New_Memory_Face(g_FTLibrary, m_FontData.GetPtr(), (FT_Long)m_FontData.GetSize(), 0, &m_pPrivateData->m_FTFace))
		return false;

	// Create image atlas
	m_CacheImage.Create(FImage::FMT_GREY8, g_FontCacheSizes[m_iCacheSize].w, g_FontCacheSizes[m_iCacheSize].h);
	m_CacheImage.ClearToBlack();

	// Create packer helper
	m_Packer.Reset(FNew FAtlasPacker(m_CacheImage));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CacheGlyph
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::CacheGlyph(uint32 CharacterCode, int Size)
{
	if (!m_pPrivateData)
		return false;

	int iGlyph = GetGlyphIndex(CharacterCode);
	uint64 Key = GetGlyphKey(iGlyph, Size);

	if (m_GlyphMap.Find(Key))
	{
		m_GlyphMap[Key].m_FrameTouched = m_Frame;
		return true;
	}

	FT_Face& FTFace = m_pPrivateData->m_FTFace;
	FT_VERIFY( FT_Set_Pixel_Sizes(FTFace, 0, Size) );
	FT_VERIFY( FT_Load_Glyph(FTFace, iGlyph, FT_LOAD_RENDER) );

	const FT_Bitmap& FTBitmap = FTFace->glyph->bitmap;

	int GlyphWidth = FTBitmap.width;
	int GlyphHeight = FTBitmap.rows;
	ivec2 GlyphPosition;

	F_ASSERT(GlyphWidth >= 0 && GlyphHeight >= 0);

	// Add glyph entry
	{
		LGlyph& rGlyph = m_GlyphMap[Key];
		rGlyph.m_FrameTouched = m_Frame;
		rGlyph.m_AdvanceX = int16(FTFace->glyph->advance.x >> 6);
		rGlyph.m_OffsetX = FTFace->glyph->bitmap_left;
		rGlyph.m_OffsetY = -FTFace->glyph->bitmap_top;
	}

	if (GlyphWidth == 0 || GlyphHeight == 0)
	{
		// Zero-area glyph
		LGlyph& rGlyph = m_GlyphMap[Key];
		rGlyph.m_x0 = 0;
		rGlyph.m_y0 = 0;
		rGlyph.m_x1 = 0;
		rGlyph.m_y1 = 0;
	}
	else if (m_Packer->Pack(ivec2(GlyphWidth, GlyphHeight), GlyphPosition))
	{
		// Glyph fits in cache
		for (int y = 0; y < GlyphHeight; y++)
		{
			uint8* pDst = m_CacheImage.GetDataPtr() + (GlyphPosition.y + y)*m_CacheImage.GetWidth() + GlyphPosition.x;
			uint8* pSrc = FTBitmap.buffer + y*FTBitmap.pitch;

			FMemCopy(pDst, pSrc, GlyphWidth);
		}

		LGlyph& rGlyph = m_GlyphMap[Key];
		rGlyph.m_x0 = GlyphPosition.x;
		rGlyph.m_y0 = GlyphPosition.y;
		rGlyph.m_x1 = GlyphPosition.x + GlyphWidth;
		rGlyph.m_y1 = GlyphPosition.y + GlyphHeight;
	}
	else
	{
		// Glyph does not fit in cache
		// Try removing all unused glyphs and repack from largest to smallest
		// and if that doesn't do it we resize cache texture

		// Define the size if the input glyph
		{
			LGlyph& rGlyph = m_GlyphMap[Key];
			rGlyph.m_x0 = 0;
			rGlyph.m_y0 = 0;
			rGlyph.m_x1 = GlyphWidth;
			rGlyph.m_y1 = GlyphHeight;
		}

		// Build array and remove unused
		FArrayPOD<LGlyph*> GlyphArray;
		LGlyphMap::LIterator It = m_GlyphMap.GetIterator();
		for (; It; ++It)
		{
			if (It->m_FrameTouched < m_Frame)
				It = m_GlyphMap.Remove(It);
			else
				GlyphArray.PushBack(&*It);
		}

		// Sort on size
		GlyphArray.Sort(LSortContext::Compare);

		//m_CacheImage.Save(FStringFormat("c:/fontcache_pre_%x.tga", (int32)this));

		// Repack
		LGlyph* pCurrentGlyph = &m_GlyphMap[Key];
		while (!RepackGlyphs(GlyphArray, pCurrentGlyph, Size))
		{
			m_iCacheSize++;
			if (g_FontCacheSizes[m_iCacheSize].w == 0)
				F_BREAKPOINT;
		}

		//m_CacheImage.Save(FStringFormat("c:/fontcache_post_%x.tga", (int32)this));
	}

	m_bDirty = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CacheString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::CacheString(const FString& Str, int Size)
{
	if (!m_pPrivateData)
		return false;

	for (int i = Str.GetLength(); i--;)
	{
		if (!CacheGlyph(Str[i], Size))
			return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepackGlyphs
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::RepackGlyphs(const FArrayPOD<LGlyph*>& SortedGlyphs, LGlyph* pCurrentGlyph, int Size)
{
	FImage NewCacheImage;
	NewCacheImage.Create(m_CacheImage.GetFormat(), g_FontCacheSizes[m_iCacheSize].w, g_FontCacheSizes[m_iCacheSize].h);
	NewCacheImage.ClearToBlack();

	m_Packer.Reset(FNew FAtlasPacker(NewCacheImage));

	ivec2 GlyphPosition;
	FArrayPOD<ivec2> GlyphPositions;

	// Try packing all sorted glyphs, begin with the largest
	for (int i = SortedGlyphs.GetLength(); i--;)
	{
		LGlyph* pGlyph = SortedGlyphs[i];
		int GlyphWidth = pGlyph->m_x1 - pGlyph->m_x0;
		int GlyphHeight = pGlyph->m_y1 - pGlyph->m_y0;

		if (GlyphWidth > 0 && GlyphHeight > 0)
		{
			if (!m_Packer->Pack(ivec2(GlyphWidth, GlyphHeight), GlyphPosition))
				return false;

			GlyphPositions.PushBack(GlyphPosition);
		}
	}

	// We successfully packed all glyphs we need to copy the bitmaps from the old cache to the new
	for (int i = 0; i < SortedGlyphs.GetLength(); i++)
	{
		LGlyph* pGlyph = SortedGlyphs[i];
		int GlyphWidth = pGlyph->m_x1 - pGlyph->m_x0;
		int GlyphHeight = pGlyph->m_y1 - pGlyph->m_y0;

		if (GlyphWidth > 0 && GlyphHeight > 0)
		{
			GlyphPosition = GlyphPositions.PopBack();

			if (pGlyph == pCurrentGlyph)
			{
				// The current glyphs isn't in the old cache so ask FreeType for it
				const FT_Face& FTFace = m_pPrivateData->m_FTFace;
				const FT_Bitmap& FTBitmap = FTFace->glyph->bitmap;

				for (int y = 0; y < GlyphHeight; y++)
				{
					uint8* pDst = NewCacheImage.GetDataPtr() + (GlyphPosition.y + y)*NewCacheImage.GetWidth() + GlyphPosition.x;
					uint8* pSrc = FTBitmap.buffer + y*FTBitmap.pitch;

					FMemCopy(pDst, pSrc, GlyphWidth);
				}
			}
			else if (GlyphWidth > 0 && GlyphHeight > 0)
				m_CacheImage.Blit(NewCacheImage, ivec2(pGlyph->m_x0, pGlyph->m_y0), GlyphPosition, ivec2(GlyphWidth, GlyphHeight));

			pGlyph->m_x0 = GlyphPosition.x;
			pGlyph->m_y0 = GlyphPosition.y;
			pGlyph->m_x1 = GlyphPosition.x + GlyphWidth;
			pGlyph->m_y1 = GlyphPosition.y + GlyphHeight;
		}
	}

	m_CacheImage = NewCacheImage;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFreeTypeFont::BuildTexture()
{
	if (m_bDirty)
	{
		m_bDirty = false;

		int Width = m_CacheImage.GetWidth();
		int Height = m_CacheImage.GetHeight();

		FImage ImageRGBA;
		ImageRGBA.Create(FImage::FMT_RGBA8, Width, Height);

		for (int y = Height; y--;)
		{
			for (int x = Width; x--;)
			{
				int Alpha = m_CacheImage.GetDataPtr()[y * Width + x];

				ImageRGBA.SetPixel(x, y, FColor32(255, 255, 255, Alpha));
			}
		}

		m_CacheTexture->Destroy();
		m_CacheTexture->Create(ImageRGBA, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_NONE);

		//m_CacheImage.Save(FStringFormat("c:/fontcache_%x.tga", (int32)this));
	}

	m_Frame++;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::GetGlyphInfo(uint32 CharacterCode, int Size, FFontGlyphInfo& rInfo)
{
	if (CacheGlyph(CharacterCode, Size))
	{
		uint32 iGlyph = GetGlyphIndex(CharacterCode);
		uint64 Key = GetGlyphKey(iGlyph, Size);

		F_ASSERT(m_GlyphMap.IsKeyUsed(Key));

		const LGlyph& Glyph = m_GlyphMap[Key];

		rInfo.m_MinUV.x = Glyph.m_x0;
		rInfo.m_MinUV.y = Glyph.m_y0;
		rInfo.m_MaxUV.x = Glyph.m_x1;
		rInfo.m_MaxUV.y = Glyph.m_y1;
		rInfo.m_Offset.x = Glyph.m_OffsetX;
		rInfo.m_Offset.y = Glyph.m_OffsetY;
		rInfo.m_AdvanceX = Glyph.m_AdvanceX;

		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMetrics
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::GetMetrics(int Size, FFontMetrics& rMetrics)
{
	FT_Face& FTFace = m_pPrivateData->m_FTFace;

	FT_VERIFY( FT_Set_Pixel_Sizes(FTFace, 0, Size) );

	// Work out a value of the visual ascender by testing with O and X
	FFontGlyphInfo VisualAscenderGlyph;

	GetGlyphInfo('O', Size, VisualAscenderGlyph);
	rMetrics.m_VisualAscender = VisualAscenderGlyph.m_MaxUV.y - VisualAscenderGlyph.m_MinUV.y;
	GetGlyphInfo('X', Size, VisualAscenderGlyph);
	rMetrics.m_VisualAscender = FMax(rMetrics.m_VisualAscender, VisualAscenderGlyph.m_MaxUV.y - VisualAscenderGlyph.m_MinUV.y);

	rMetrics.m_Height = int16(FTFace->size->metrics.height >> 6);
	rMetrics.m_Ascender = int16(FTFace->size->metrics.ascender >> 6);
	rMetrics.m_Descender = int16(FTFace->size->metrics.descender >> 6);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RasterString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFreeTypeFont::RasterString(FImage& rDest, const FString& Str, int Size)
{
	if (!CacheString(Str, Size))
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
	rDest.Create(FImage::FMT_GREY8, ImageSize.x, ImageSize.y);
	rDest.ClearToBlack();

	ivec2 GlyphPos(0, 0);

	for (const char* pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphInfo(*pStr, Size, GlyphInfo);

		m_CacheImage.Blit(rDest, GlyphInfo.m_MinUV, GlyphPos + GlyphInfo.m_Offset, GlyphInfo.m_MaxUV - GlyphInfo.m_MinUV);

		GlyphPos.x += GlyphInfo.m_AdvanceX;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetKerning
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FFreeTypeFont::GetKerning(uint32 iGlyphLeft, uint32 iGlyph)
{
	FT_Vector Delta;
	FT_Get_Kerning(m_pPrivateData->m_FTFace, iGlyphLeft, iGlyph, FT_KERNING_DEFAULT, &Delta);
	return Delta.x >> 6;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint64 FFreeTypeFont::GetGlyphKey(uint32 iGlyph, int Size)
{
	return uint64(iGlyph) | (uint64(Size) << 32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphIndex
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint32 FFreeTypeFont::GetGlyphIndex(uint32 CharacterCode)
{
	return (uint32)FT_Get_Char_Index(m_pPrivateData->m_FTFace, CharacterCode);
}
