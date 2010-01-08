// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/registryutil.h>
#include <framework/base/registry.h>
#include <framework/render/renderdevice.h>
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
	m_Texture.Reset(new CTexture);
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
int CBitmapFont::MeasureString(const CString &String, fp32 Size) const
{
	return m_Spacing * String.GetLength() + (m_CharWidth - m_Spacing);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetGlyphCoords
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CBitmapFont::GetGlyphCoords(uint8 c, int &u, int &v) const
{
	u = m_CharWidth * (c % m_CharCountX);
	v = m_CharHeight * (c / m_CharCountY);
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
NFramework::CTrueTypeFont::CTrueTypeFont() : m_pFont(0x0), m_iCacheSize(0)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CTrueTypeFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CTrueTypeFont::~CTrueTypeFont()
{
	delete (stbtt_fontinfo*)m_pFont;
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
	stbtt_fontinfo *pFont = new stbtt_fontinfo;
	stbtt_InitFont(pFont, m_FontData.GetPtr(), 0);
	m_pFont = pFont;

	m_CacheImage.Create(CImage::FMT_GREY8, g_FontCacheSizes[m_iCacheSize].w, g_FontCacheSizes[m_iCacheSize].h);
	m_CacheImage.ClearToBlack();
	m_Packer.Reset(new CAtlasPacker(m_CacheImage));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CacheGlyph
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::CacheGlyph(uint8 Glyph, fp32 PixelSize)
{
	stbtt_fontinfo *pFont = (stbtt_fontinfo*)m_pFont;
	int iGlyph = stbtt_FindGlyphIndex(pFont, Glyph);
	F_ASSERT(iGlyph >= 0 && iGlyph < 256);

	SGlyph &rGlyph = m_Glyphs[iGlyph];
	rGlyph.m_bUsed = true;
	if (rGlyph.m_bCached)
		return true;

	int AdvanceX;
	int LeftSideBearing;
	int x0, x1, y0, y1;

	fp32 Scale = stbtt_ScaleForPixelHeight(pFont, PixelSize);
	ivec2 GlyphBitmapPos;

	stbtt_GetGlyphHMetrics(pFont, iGlyph, &AdvanceX, &LeftSideBearing);
	stbtt_GetGlyphBitmapBox(pFont, iGlyph, Scale, Scale, &x0, &y0, &x1, &y1);

	int GlyphWidth = x1 - x0;
	int GlyphHeight = y1 - y0;
	F_ASSERT(GlyphWidth >= 0 && GlyphHeight >= 0);

	rGlyph.m_bUsed = true;
	rGlyph.m_bCached = true;
	rGlyph.m_Size = Scale;
	rGlyph.m_AdvanceX = Scale*AdvanceX;

	if (m_Packer->Pack(GlyphWidth, GlyphHeight, GlyphBitmapPos))
	{
		// Glyph fits in cache... raster it
		uint8 *pBitmap = m_CacheImage.GetDataPtr() + GlyphBitmapPos.y*m_CacheImage.GetWidth() + GlyphBitmapPos.x;
		stbtt_MakeGlyphBitmap(pFont, pBitmap, GlyphWidth, GlyphHeight, m_CacheImage.GetWidth(), Scale, Scale, iGlyph);

		rGlyph.m_x0 = GlyphBitmapPos.x;
		rGlyph.m_y0 = GlyphBitmapPos.y;
		rGlyph.m_x1 = GlyphBitmapPos.x+GlyphWidth;
		rGlyph.m_y1 = GlyphBitmapPos.y+GlyphHeight;
		rGlyph.m_Area = GlyphWidth*GlyphHeight;
	}
	else
	{
		// Glyph does not fit in cache
		// Try removing all unused glyphs and repack from largest to smallest
		// and if that doesn't do it we resize cache texture
		TInplaceArray<uint8, 256, true> iUsedGlyphs;
	
		for (int i = 256; i--;)
		{
			if (m_Glyphs[i].m_bUsed)
			{
				iUsedGlyphs.PushBack(i);
				m_Glyphs[i].m_bCached = true;
			}
			else
				m_Glyphs[i].m_bCached = false;
		}

		// This is the glyph that was cached
		rGlyph.m_bCached = false;
		rGlyph.m_x0 = 0;
		rGlyph.m_y0 = 0;
		rGlyph.m_x1 = GlyphWidth;
		rGlyph.m_y1 = GlyphHeight;
		rGlyph.m_Area = GlyphWidth*GlyphHeight;

		// Sort based on size
		SSortContext SortContext(m_Glyphs);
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

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CacheString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CTrueTypeFont::CacheString(const CString &Str, fp32 Size)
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

	m_Packer.Reset(new CAtlasPacker(NewCacheImage));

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
			uint8 *pBitmap = NewCacheImage.GetDataPtr() + GlyphBitmapPos.y*NewCacheImage.GetWidth() + GlyphBitmapPos.x;
			stbtt_MakeGlyphBitmap(pFont, pBitmap, GlyphWidth, GlyphHeight, NewCacheImage.GetWidth(), rGlyph.m_Size, rGlyph.m_Size, iGlyph);
		}
		else if (GlyphWidth > 0 && GlyphHeight > 0)
			m_CacheImage.Blit(NewCacheImage, rGlyph.m_x0, rGlyph.m_y0, GlyphBitmapPos.x, GlyphBitmapPos.y, GlyphWidth, GlyphHeight);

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
// Function:	MeasureString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CTrueTypeFont::MeasureString(const CString &, fp32 Size) const
{
	return 0;
}
