// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/registryutil.h>
#include <framework/base/registry.h>
#include <framework/render/color.h>
#include <framework/render/texture.h>
#include "atlaspacker.h"
#include "font.h"

// Include stb_truetype API
#define STB_TRUETYPE_IMPLEMENTATION
#define stbtt_int8		int8
#define stbtt_uint8		uint8
#define stbtt_int16		int16
#define stbtt_uint16	uint16
#define stbtt_int32		int32
#define stbtt_uint32	uint32
#include <sdk/stb_truetype/stb_truetype.h>

using namespace NFramework;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CFontContainer
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CFontContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CFontContainer::CFontContainer()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CFontContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CFontContainer::~CFontContainer()
{
	for (int i = m_Fonts.GetSize(); i--;)
		delete m_Fonts[i];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Add
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CFontContainer::Add(const CString &Filename)
{
	CBlockFileReader Reader(Filename);
	return Add(Reader);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Add
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CFontContainer::Add(CInputStream &rStream)
{
	CFont *pFont;

	// Not nice...
	if (rStream.GetFormatHash() == Hash32("ttf"))
		pFont = FNew CTrueTypeFont;
	else
		pFont = FNew CBitmapFont;

	pFont->Load(rStream);
	m_Fonts.PushBack(pFont);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CBitmapFont
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CBitmapFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CBitmapFont::CBitmapFont()
{
	m_CharWidth = m_CharHeight = 0;
	m_Ready = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CBitmapFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CBitmapFont::~CBitmapFont()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CBitmapFont::Load(CInputStream &rStream)
{
	Clear();

	CRegistry Reg;

	if (!CRegistryUtil::LoadText(rStream, Reg))
		return false;

	CString TextureFilename;

	// Read properties
	Reg.GetValue("Texture", TextureFilename);
	Reg.GetValue("Spacing", m_Spacing);
	Reg.GetValue("Offset", m_Offset);

	// Read texture
	m_Texture.Reset(FNew CTexture);
	m_Texture->Create(TextureFilename, RD_FILTER_NEAREST, RD_CLAMP_NONE);

//	if (m_Texture->GetWidth() % m_CharWidth || m_Texture->GetHeight() % m_CharHeight)
//		return false;

	m_CharWidth = m_Texture->GetWidth() / 16;
	m_CharHeight = m_Texture->GetHeight() / 16;
	m_CharCountX = 16;
	m_CharCountY = 16;

	m_Ready = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CBitmapFont::Clear()
{
	m_Texture.Reset();
	m_Ready = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CBitmapFont::MeasureString(const CString &String, int Size)
{
	return m_Spacing * String.GetLength() + (m_CharWidth - m_Spacing);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphCoords
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBitmapFont::GetGlyphCoords(uint8 Glyph, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset, int Size)
{
	rMinUV.x = m_CharWidth * (Glyph % m_CharCountX);
	rMinUV.y = m_CharHeight * (Glyph / m_CharCountY);
	rMaxUV.x = rMinUV.x + m_CharWidth;
	rMaxUV.y = rMinUV.y + m_CharHeight;
	rOffset = ivec2(0, 0);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphMetrics
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CBitmapFont::GetGlyphMetrics(uint8 Glyph, int &rAdvance, int Size)
{
	rAdvance = m_Spacing;
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CTrueTypeFont
//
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
// Function:	CTrueTypeFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CTrueTypeFont::CTrueTypeFont() : m_bDirty(false), m_pFont(0x0), m_iCacheSize(0)
{
	m_CacheTexture.Reset(FNew CTexture);

	MemZero(m_Glyphs, sizeof(m_Glyphs));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CTrueTypeFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CTrueTypeFont::~CTrueTypeFont()
{
	delete (stbtt_fontinfo*)m_pFont;

	for (int iSize = 0; iSize < TTF_MAX_SIZE; iSize++)
	{
		F_SAFEARRAYDELETE(m_Glyphs[iSize]);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::Load(CInputStream &rStream)
{
	F_ASSERT2(m_pFont == 0x0, "Font already loaded");

	if (!rStream.IsReady())
		return false;

	// Read data
	rStream.Pipe(m_FontData);

	// Init font
	stbtt_fontinfo *pFont = FNew stbtt_fontinfo;
	stbtt_InitFont(pFont, m_FontData.GetPtr(), 0);
	m_pFont = pFont;

	m_CacheImage.Create(CImage::FMT_GREY8, g_FontCacheSizes[m_iCacheSize].w, g_FontCacheSizes[m_iCacheSize].h);
	m_CacheImage.ClearToBlack();
	m_Packer.Reset(FNew CAtlasPacker(m_CacheImage));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CacheGlyph
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::CacheGlyph(uint8 iGlyph, int Size)
{
	F_ASSERT2(Size > 0 && Size < TTF_MAX_SIZE, "Font size out of range");

	stbtt_fontinfo *pFont = (stbtt_fontinfo*)m_pFont;

	if (m_Glyphs[Size] == 0x0)
		m_Glyphs[Size] = FNew SGlyph [256];

	SGlyph &rGlyph = m_Glyphs[Size][iGlyph];
	rGlyph.m_bUsed = true;
	if (rGlyph.m_bCached)
		return true;

	int stbGlyph = stbtt_FindGlyphIndex(pFont, iGlyph);

	int AdvanceX;
	int LeftSideBearing;
	int x0, x1, y0, y1;

	fp32 Scale = stbtt_ScaleForPixelHeight(pFont, (fp32)Size);
	ivec2 GlyphBitmapPos;

	stbtt_GetGlyphHMetrics(pFont, stbGlyph, &AdvanceX, &LeftSideBearing);
	stbtt_GetGlyphBitmapBox(pFont, stbGlyph, Scale, Scale, &x0, &y0, &x1, &y1);

	int GlyphWidth = x1 - x0;
	int GlyphHeight = y1 - y0;
	F_ASSERT(GlyphWidth >= 0 && GlyphHeight >= 0);

	rGlyph.m_bUsed = true;
	rGlyph.m_bCached = true;
	rGlyph.m_Size = Size;
	rGlyph.m_AdvanceX = Scale*AdvanceX;
	rGlyph.m_OffsetX = x0;
	rGlyph.m_OffsetY = y0;

	if (m_Packer->Pack(GlyphWidth, GlyphHeight, GlyphBitmapPos))
	{
		// Glyph fits in cache... raster it
		uint8 *pBitmap = m_CacheImage.GetDataPtr() + GlyphBitmapPos.y*m_CacheImage.GetWidth() + GlyphBitmapPos.x;
		stbtt_MakeGlyphBitmap(pFont, pBitmap, GlyphWidth, GlyphHeight, m_CacheImage.GetWidth(), Scale, Scale, stbGlyph);

		rGlyph.m_x0 = GlyphBitmapPos.x;
		rGlyph.m_y0 = GlyphBitmapPos.y;
		rGlyph.m_x1 = GlyphBitmapPos.x+GlyphWidth;
		rGlyph.m_y1 = GlyphBitmapPos.y+GlyphHeight;
	}
	else
	{
		// Glyph does not fit in cache
		// Try removing all unused glyphs and repack from largest to smallest
		// and if that doesn't do it we resize cache texture
		TInplaceArray<uint8, 256, true> iUsedGlyphs;
	
		for (int i = 256; i--;)
		{
			if (m_Glyphs[Size][i].m_bUsed)
			{
				iUsedGlyphs.PushBack(i);
				m_Glyphs[Size][i].m_bCached = true;
			}
			else
				m_Glyphs[Size][i].m_bCached = false;
		}

		// This is the glyph that was cached
		rGlyph.m_bCached = false;
		rGlyph.m_x0 = 0;
		rGlyph.m_y0 = 0;
		rGlyph.m_x1 = GlyphWidth;
		rGlyph.m_y1 = GlyphHeight;

		// Sort based on size
		SSortContext SortContext(m_Glyphs[Size]);
		iUsedGlyphs.Sort(SSortContext::Compare, &SortContext);

		// Repack all glyphs in a more optimal way
		while (!RepackGlyphs(iUsedGlyphs))
		{
			m_iCacheSize++;
			if (g_FontCacheSizes[m_iCacheSize].w == 0)
				F_BREAKPOINT;
		}

		rGlyph.m_bCached = true;
	}

	m_bDirty = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CacheString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::CacheString(const CString &Str, int Size)
{
	if (m_pFont == 0x0)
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
bool NFramework::CTrueTypeFont::RepackGlyphs(const TArray<uint8, true> &iGlyphs)
{
	stbtt_fontinfo *pFont = (stbtt_fontinfo*)m_pFont;
	
	CImage NewCacheImage;
	NewCacheImage.Create(m_CacheImage.GetFormat(), g_FontCacheSizes[m_iCacheSize].w, g_FontCacheSizes[m_iCacheSize].h);
	NewCacheImage.ClearToBlack();

	m_Packer.Reset(FNew CAtlasPacker(NewCacheImage));

	ivec2 GlyphBitmapPos;
	SGlyph GlyphCopies[256];
	MemCopy(GlyphCopies, m_Glyphs, sizeof(m_Glyphs));

	for (int i = iGlyphs.GetSize(); i--;)
	{
		int iGlyph = iGlyphs[i];

		SGlyph &rGlyph = GlyphCopies[iGlyph];
		int GlyphWidth = rGlyph.m_x1 - rGlyph.m_x0;
		int GlyphHeight = rGlyph.m_y1 - rGlyph.m_y0;

		if (!m_Packer->Pack(GlyphWidth, GlyphHeight, GlyphBitmapPos))
			return false;

		if (!rGlyph.m_bCached)
		{
			fp32 Scale = stbtt_ScaleForPixelHeight(pFont, (fp32)rGlyph.m_Size);
			uint8 *pBitmap = NewCacheImage.GetDataPtr() + GlyphBitmapPos.y*NewCacheImage.GetWidth() + GlyphBitmapPos.x;
			stbtt_MakeCodepointBitmap(pFont, pBitmap, GlyphWidth, GlyphHeight, NewCacheImage.GetWidth(), Scale, Scale, iGlyph);
		}
		else if (GlyphWidth > 0 && GlyphHeight > 0)
			m_CacheImage.Blit(NewCacheImage, ivec2(rGlyph.m_x0, rGlyph.m_y0), GlyphBitmapPos, ivec2(GlyphWidth, GlyphHeight));

		rGlyph.m_x0 = GlyphBitmapPos.x;
		rGlyph.m_y0 = GlyphBitmapPos.y;
		rGlyph.m_x1 = GlyphBitmapPos.x+GlyphWidth;
		rGlyph.m_y1 = GlyphBitmapPos.y+GlyphHeight;
	}

	MemCopy(m_Glyphs, GlyphCopies, sizeof(m_Glyphs));

	m_CacheImage = NewCacheImage;

	return true;
}
			 
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PrepareRender
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CTrueTypeFont::PrepareRender()
{
	if (m_bDirty)
	{
		m_bDirty = false;

		int Width = m_CacheImage.GetWidth();
		int Height = m_CacheImage.GetHeight();

		CImage ImageRGBA;
		ImageRGBA.Create(CImage::FMT_RGBA8, Width, Height);
		
		for (int y = Height; y--;)
		{
			for (int x = Width; x--;)
			{
				int Alpha = m_CacheImage.GetDataPtr()[y * Height + x];

				ImageRGBA.SetPixel(x, y, CColor(255, 255, 255, Alpha));
			}
		}

		m_CacheTexture->Destroy();
		m_CacheTexture->Create(ImageRGBA, RD_FILTER_NEAREST, RD_CLAMP_NONE);

//		m_CacheImage.Save("e:/fontcache.tga");
	}

	for (int iSize = 0; iSize < TTF_MAX_SIZE; iSize++)
	{
		if (m_Glyphs[iSize] == 0x0)
			continue;

		for (int iGlyph = 0; iGlyph < 256; iGlyph++)
			m_Glyphs[iSize][iGlyph].m_bUsed = false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MeasureString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CTrueTypeFont::MeasureString(const CString &Str, int Size)
{
	int w = 0;
	int Advance;

	for (int i = Str.GetLength(); i--;)
	{
		GetGlyphMetrics(Str[i], Advance, Size);
		w += Advance;
	}

	return w;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphCoords
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::GetGlyphCoords(uint8 iGlyph, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset, int Size)
{
	F_ASSERT(m_Glyphs[Size][iGlyph].m_bCached);
	const SGlyph &Glyph = m_Glyphs[Size][iGlyph];

	rMinUV.x = Glyph.m_x0;
	rMinUV.y = Glyph.m_y0;
	rMaxUV.x = Glyph.m_x1;
	rMaxUV.y = Glyph.m_y1;
	rOffset.x = Glyph.m_OffsetX;
	rOffset.y = Glyph.m_OffsetY + 12;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphMetrics
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::GetGlyphMetrics(uint8 iGlyph, int &rAdvance, int Size)
{
	if (!CacheGlyph(iGlyph, Size))
		return false;

	rAdvance = (int)(m_Glyphs[Size][iGlyph].m_AdvanceX + 0.5f);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RasterString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::RasterString(CImage &rDest, const CString &Str, int Size)
{
	if (!CacheString(Str, Size))
		return false;

	int Advance;
	ivec2 MinUV;
	ivec2 MaxUV;
	ivec2 Offset;
	ivec2 ImageSize(0, 0);

	// Measure
	for (const char *pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphCoords(*pStr, MinUV, MaxUV, Offset, Size);
		GetGlyphMetrics(*pStr, Advance, Size);

		int GlyphWidth = MaxUV.x - MinUV.x;
		int GlyphHeight = MaxUV.y - MinUV.y;

		ImageSize.x += Advance;
		ImageSize.y = Max(ImageSize.y, GlyphHeight+Offset.y);
	}

	// Create image
	rDest.Create(CImage::FMT_GREY8, ImageSize.x, ImageSize.y);
	rDest.ClearToBlack();

	ivec2 GlyphPos(0, 0);

	for (const char *pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphCoords(*pStr, MinUV, MaxUV, Offset, Size);
		GetGlyphMetrics(*pStr, Advance, Size);

		m_CacheImage.BlitSafe(rDest, MinUV, GlyphPos+Offset, MaxUV-MinUV);

		GlyphPos.x += Advance;
	}

	return true;
}
