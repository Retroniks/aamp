// ----------------------------------------------------------------
// File: glyphcache.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "glyphcache.h"
#include "font.h"

#include <framework/sdk/freetype/include/ft2build.h>
#include FT_FREETYPE_H

// ----------------------------------------------------------------
// Function:	GlyphCompare
// Description: N/A
// ----------------------------------------------------------------
static bool GlyphCompare(FCachedGlyph* const& pGlyph0, FCachedGlyph* const& pGlyph1, void* pContext)
{
	int32 Area0 = (pGlyph0->m_MaxUV[0] - pGlyph0->m_MinUV[0]) * (pGlyph0->m_MaxUV[1] - pGlyph0->m_MinUV[1]);
	int32 Area1 = (pGlyph1->m_MaxUV[0] - pGlyph1->m_MinUV[0]) * (pGlyph1->m_MaxUV[1] - pGlyph1->m_MinUV[1]);

	return Area0 < Area1;
}

// ----------------------------------------------------------------
// Function:	GlyphBlit
// Description: Blit the glyph bitmap to an image
// ----------------------------------------------------------------
static void GlyphBlit(const FGlyph& Glyph, FBitmap& rBitmap, const ivec2& Position)
{
	const uint8* pSrc = Glyph.m_pBitmap;
	uint8* pDst = (uint8*)rBitmap.GetDataPtr() + Position.y*rBitmap.GetWidth() + Position.x;

	for (int y = 0; y < Glyph.m_Height; y++)
	{
		FMemory::Copy(pDst, pSrc, Glyph.m_Width);

		pSrc += Glyph.m_Pitch;
		pDst += rBitmap.GetPitch();
	}
}

// ----------------------------------------------------------------
// Function:	FGlyphCache
// Description: N/A
// ----------------------------------------------------------------
FGlyphCache::FGlyphCache()
{
	m_bStale = true;
	m_Frame = 0;
}

// ----------------------------------------------------------------
// Function:	~FGlyphCache
// Description: N/A
// ----------------------------------------------------------------
FGlyphCache::~FGlyphCache()
{
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FGlyphCache::Create(int Width, int Height)
{
	F_ASSERT(FMath::IsPow2(Width) && FMath::IsPow2(Height));

	// Create image
	m_Bitmap.Create(FBitmap::FMT_GREY8, Width, Height);
	m_Bitmap.ClearToBlack();

	// Create packer
	m_Packer.Reset(new FAtlasPacker(m_Bitmap.GetDimensions()));
}

// ----------------------------------------------------------------
// Function:	BuildTexture
// Description: N/A
// ----------------------------------------------------------------
void FGlyphCache::BuildTexture()
{
	if (m_bStale)
	{
		m_bStale = false;
		
		int Width = m_Bitmap.GetWidth();
		int Height = m_Bitmap.GetHeight();

		FBitmap BitmapRGBA;
		BitmapRGBA.Create(FBitmap::FMT_RGBA8, Width, Height);

		for (int y = Height; y--;)
		{
			for (int x = Width; x--;)
			{
				const int Alpha = m_Bitmap.GetPixel8(x, y);
				BitmapRGBA.SetPixel(x, y, FColor32(255, 255, 255, Alpha));
			}
		}

		if (m_Texture == nullptr)
			m_Texture = FGpuTexture::NewUniquePtr();

		m_Texture->Create(BitmapRGBA, F_GPU_TEXTURE_FILTER_NEAREST, F_GPU_TEXTURE_WRAP_REPEAT);

		//m_Bitmap.Save(FStringFormat("c:/glyphcache_%x.tga", (int32)this));

		//FLog::Print("[FGlyphCache] Font cache texture rebuilt\n");
	}

	m_Frame++;
}

// ----------------------------------------------------------------
// Function:	CacheGlyph
// Description: N/A
// ----------------------------------------------------------------
const FCachedGlyph& FGlyphCache::CacheGlyph(const FFont* pFont, uint32 Char)
{
	const uint64 Key = pFont->GetGlyphKey(Char);

	auto It = m_Glyphs.Find(Key);
	if (It)
	{
		// Cached. Touch and return
		It->m_FrameTouched = m_Frame;
		return *It;
	}

	// Mark as stale
	m_bStale = true;

	// Not cached. Rasterize and pack
	FGlyph LoadedGlyph;
	pFont->LoadGlyph(Char, LoadedGlyph);

	// Add glyph entry
	FCachedGlyph* pCachedGlyph = &m_Glyphs[Key];
	pCachedGlyph->m_Offset = LoadedGlyph.m_Offset;
	pCachedGlyph->m_AdvanceX = LoadedGlyph.m_AdvanceX;
	pCachedGlyph->m_FrameTouched = m_Frame;

	ivec2 GlyphPosition;
	ivec2 GlyphDimensions(LoadedGlyph.m_Width, LoadedGlyph.m_Height);

	if (GlyphDimensions.x == 0 || GlyphDimensions.y == 0)
	{
		// Zero-area glyph. No need to pack
		pCachedGlyph->m_MinUV = FVector2<int16>(0, 0);
		pCachedGlyph->m_MaxUV = FVector2<int16>(0, 0);
	}
	else if (m_Packer->Pack(GlyphDimensions, GlyphPosition))
	{
		// Glyph fits in cache. Copy bitmap
		GlyphBlit(LoadedGlyph, m_Bitmap, GlyphPosition);

		pCachedGlyph->m_MinUV = FVector2<int16>(GlyphPosition);
		pCachedGlyph->m_MaxUV = FVector2<int16>(GlyphPosition + GlyphDimensions);
	}
	else
	{
		// Glyph does not fit in cache. Try with removing all
		// unused glyphs and repack from largest to smallest

		// Define the size if the input glyph
		pCachedGlyph->m_MinUV = FVector2<int16>(0, 0);
		pCachedGlyph->m_MaxUV = FVector2<int16>(GlyphDimensions);

		//m_Bitmap.Save(FStringFormat("c:/glyphcache_pre_%x.bmp", (int32)this));

		// Repack
		if (!RepackAllGlyphs(Key, LoadedGlyph))
		{
			FLog::Print("[FGlyphCache] Cache is full\n");
			F_BREAKPOINT;
		}

		// Update stale pointer
		pCachedGlyph = &m_Glyphs[Key];

		//m_Bitmap.Save(FStringFormat("c:/glyphcache_post_%x.bmp", (int32)this));
	}

	return *pCachedGlyph;
}

// ----------------------------------------------------------------
// Function:	RepackAllGlyphs
// Description: N/A
// ----------------------------------------------------------------
bool FGlyphCache::RepackAllGlyphs(uint64 LoadedKey, const FGlyph& LoadedGlyph)
{
	LGlyphMap::LIterator It;

	// Remove unused
	for (It = m_Glyphs.GetIterator(); It;)
	{
		if (It->m_FrameTouched < m_Frame)
			It = m_Glyphs.Remove(It);
		else
			++It;
	}

	// This is the glyph currently being put into the cache
	FCachedGlyph* pCurrentCachedGlyph = &m_Glyphs[LoadedKey];

	// Build an array with all used glyphs
	FArrayPOD<FCachedGlyph*> GlyphArray;
	GlyphArray.Reserve(m_Glyphs.GetNum());

	for (It = m_Glyphs.GetIterator(); It; ++It)
		GlyphArray.PushBack(&*It);

	// Sort used glyphs on size
	GlyphArray.Sort(GlyphCompare);

	FBitmap NewBitmap;
	NewBitmap.Create(m_Bitmap.GetFormat(), m_Bitmap.GetWidth(), m_Bitmap.GetHeight());
	NewBitmap.ClearToBlack();

	m_Packer.Reset(new FAtlasPacker(NewBitmap.GetDimensions()));

	// Try packing all sorted glyphs, begin with the largest
	FArrayPOD<ivec2> GlyphPositions;
	GlyphPositions.Reserve(GlyphArray.GetNum());

	for (int i = GlyphArray.GetNum(); i--;)
	{
		FCachedGlyph* pGlyph = GlyphArray[i];

		ivec2 GlyphPosition;
		ivec2 GlyphDimensions = pGlyph->GetDimensions();

		if (GlyphDimensions.x > 0 && GlyphDimensions.y > 0)
		{
			if (!m_Packer->Pack(GlyphDimensions, GlyphPosition))
				return false;

			GlyphPositions.PushBack(GlyphPosition);
		}
	}

	// We successfully packed all glyphs. We need to copy all bitmaps
	// from the old cache to the new. Note that the current glyph isn't
	// in the old cache since it didn't fit
	for (int i = 0; i < GlyphArray.GetNum(); i++)
	{
		FCachedGlyph* pGlyph = GlyphArray[i];
		ivec2 GlyphDimensions = pGlyph->GetDimensions();

		if (GlyphDimensions.x > 0 && GlyphDimensions.y > 0)
		{
			ivec2 GlyphPosition = GlyphPositions.PopBack();

			if (pGlyph == pCurrentCachedGlyph)
				GlyphBlit(LoadedGlyph, NewBitmap, GlyphPosition);
			else
				m_Bitmap.Blit(NewBitmap, ivec2(pGlyph->m_MinUV), GlyphPosition, GlyphDimensions);

			pGlyph->m_MinUV = FVector2<int16>(GlyphPosition);
			pGlyph->m_MaxUV = FVector2<int16>(GlyphPosition + GlyphDimensions);
		}
	}

	m_Bitmap = NewBitmap;

	return true;
}
