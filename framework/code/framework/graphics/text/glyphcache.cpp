// ----------------------------------------------------------------
// File: glyphcache.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_transfer.h>
#include "glyphcache.h"
#include "font.h"

// ----------------------------------------------------------------
// Struct:		FCoverageGammaLUT
// Description:	Coverage-gamma LUT that thickens thin stems for better visual quality
// ----------------------------------------------------------------
struct FCoverageGammaLUT
{
	static constexpr float32 GAMMA = 1.0f;

	FCoverageGammaLUT()
	{
		m_aTable[0] = 0;

		if constexpr (GAMMA == 1.0f)
		{
			for (int i = 1; i < 256; i++)
				m_aTable[i] = uint8(i);
		}
		else
		{
			for (int i = 1; i < 256; i++)
				m_aTable[i] = uint8(FMath::Round(255.0f * FMath::Pow(i / 255.0f, 1.0f / GAMMA)));
		}
	}

	uint8 m_aTable[256];
};

static const FCoverageGammaLUT g_CoverageGammaLUT;

// ----------------------------------------------------------------
// Function:	GlyphCompare
// Description:	N/A
// ----------------------------------------------------------------
static bool GlyphCompare(FCachedGlyph* const& pGlyph0, FCachedGlyph* const& pGlyph1, void* /*pContext*/)
{
	const int Area0 = (int(pGlyph0->m_MaxUV[0]) - int(pGlyph0->m_MinUV[0])) * (int(pGlyph0->m_MaxUV[1]) - int(pGlyph0->m_MinUV[1]));
	const int Area1 = (int(pGlyph1->m_MaxUV[0]) - int(pGlyph1->m_MinUV[0])) * (int(pGlyph1->m_MaxUV[1]) - int(pGlyph1->m_MinUV[1]));

	return Area0 < Area1;
}

// ----------------------------------------------------------------
// Function:	GlyphBlit
// Description:	Blit the glyph bitmap to an image, applying coverage gamma
// ----------------------------------------------------------------
static void GlyphBlit(const FGlyph& Glyph, FBitmap& rBitmap, const ivec2& Position)
{
	const uint8* pSrc = Glyph.m_pBitmap;
	uint8* pDst = (uint8*)rBitmap.GetDataPtr() + Position.y*rBitmap.GetWidth() + Position.x;

	for (int y = 0; y < Glyph.m_Height; y++)
	{
		if (Glyph.m_Format == FGlyph::FORMAT_MONO)
		{
			for (int x = 0; x < Glyph.m_Width; x++)
				pDst[x] = (pSrc[x >> 3] & (0x80 >> (x & 7))) ? 255 : 0;
		}
		else if (Glyph.m_Format == FGlyph::FORMAT_GRAY)
		{
			for (int x = 0; x < Glyph.m_Width; x++)
				pDst[x] = g_CoverageGammaLUT.m_aTable[pSrc[x]];
		}

		pSrc += Glyph.m_Pitch;
		pDst += rBitmap.GetPitch();
	}
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGlyphCache::Create(FGpuContext* pContext, int Width, int Height)
{
	F_ASSERT(FMath::IsPowerOfTwo(Width) && FMath::IsPowerOfTwo(Height));

	m_pContext = pContext;

	// Create image
	m_Bitmap.Create(FBitmap::FMT_R8_LINEAR, Width, Height);
	m_Bitmap.ClearToBlack();

	// Create packer
	m_Packer.Reset(new FAtlasPacker(m_Bitmap.GetDimensions()));

	// Create the GPU texture once with no initial data; content is populated via uploads
	FGpuTextureDesc Desc;
	Desc.m_Format = F_GPU_TEXTURE_FORMAT_R8;
	Desc.m_Width = uint16(Width);
	Desc.m_Height = uint16(Height);
	m_Texture.Reset(m_pContext->CreateTexture(Desc));
}

// ----------------------------------------------------------------
// Function:	UpdateTexture
// Description:	N/A
// ----------------------------------------------------------------
void FGlyphCache::UpdateTexture()
{
	constexpr int MAX_SUB_DATA_UPLOADS = 16;

	FGpuTransferManager* pTransfer = m_pContext->GetTransferManager();

	if (m_bRequiresFullUpload || m_DirtyRects.GetNum() > MAX_SUB_DATA_UPLOADS)
	{
		// Full repack occurred or too many dirty rects
		pTransfer->UploadTextureData(m_Texture.GetPtr(), m_Bitmap.GetDataPtr(), 0, 0);
	}
	else if (m_DirtyRects.IsNonEmpty())
	{
		// Upload only the newly packed sub-regions
		for (const LDirtyRect& Rect : m_DirtyRects)
		{
			const uint8* pSrc = static_cast<const uint8*>(m_Bitmap.GetDataPtr()) + Rect.m_Position.y * m_Bitmap.GetPitch() + Rect.m_Position.x;

			pTransfer->UploadTextureSubData(
				m_Texture.GetPtr(),
				pSrc,
				m_Bitmap.GetPitch(),
				Rect.m_Position.x, Rect.m_Position.y,
				Rect.m_Dimensions.x, Rect.m_Dimensions.y,
				0, 0
			);
		}
	}

	m_bRequiresFullUpload = false;
	m_DirtyRects.Clear();
	m_Frame++;
}

// ----------------------------------------------------------------
// Function:	GetOccupancyPercent
// Description:	N/A
// ----------------------------------------------------------------
int FGlyphCache::GetOccupancyPercent() const
{
	const int TotalArea = m_Bitmap.GetWidth() * m_Bitmap.GetHeight();
	if (TotalArea <= 0)
		return 0;

	int UsedArea = 0;
	for (auto It = m_Glyphs.GetIterator(); It.IsValid(); ++It)
	{
		const ivec2 Dimensions = It->GetDimensions();
		UsedArea += Dimensions.x * Dimensions.y;
	}

	return 100 * UsedArea / TotalArea;
}

// ----------------------------------------------------------------
// Function:	CacheGlyph
// Description:	N/A
// ----------------------------------------------------------------
const FCachedGlyph& FGlyphCache::CacheGlyph(const FFont* pFont, uint32 Char, int SubpixelPhase)
{
	const uint64 Key = pFont->GetGlyphKey(Char, SubpixelPhase);

	auto It = m_Glyphs.Find(Key);
	if (It.IsValid())
	{
		// Cached. Touch and return
		It->m_FrameTouched = m_Frame;
		return *It;
	}

	// Not cached. Rasterize and pack
	FGlyph LoadedGlyph;
	pFont->LoadGlyph(Char, LoadedGlyph, SubpixelPhase);

	// Add glyph entry
	FCachedGlyph* pCachedGlyph = &m_Glyphs[Key];
	pCachedGlyph->m_Offset = FVector2<int16>(LoadedGlyph.m_OffsetX, LoadedGlyph.m_OffsetY);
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
		// Glyph fits in cache. Copy bitmap and record dirty rect
		GlyphBlit(LoadedGlyph, m_Bitmap, GlyphPosition);

		pCachedGlyph->m_MinUV = FVector2<int16>(GlyphPosition);
		pCachedGlyph->m_MaxUV = FVector2<int16>(GlyphPosition + GlyphDimensions);

		LDirtyRect DirtyRect;
		DirtyRect.m_Position = GlyphPosition;
		DirtyRect.m_Dimensions = GlyphDimensions;
		m_DirtyRects.PushBack(DirtyRect);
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
			FLog::Error("[FGlyphCache] Cache is full");
		}

		// Update stale pointer
		pCachedGlyph = &m_Glyphs[Key];

		//m_Bitmap.Save(FStringFormat("c:/glyphcache_post_%x.bmp", (int32)this));
	}

	return *pCachedGlyph;
}

// ----------------------------------------------------------------
// Function:	RepackAllGlyphs
// Description:	N/A
// ----------------------------------------------------------------
bool FGlyphCache::RepackAllGlyphs(uint64 LoadedKey, const FGlyph& LoadedGlyph)
{
	LGlyphMap::LIterator It;

	// Remove unused
	for (It = m_Glyphs.GetIterator(); It.IsValid();)
	{
		if (It->m_FrameTouched < m_Frame)
			It = m_Glyphs.Remove(It);
		else
			++It;
	}

	// This is the glyph currently being put into the cache
	FCachedGlyph* pCurrentCachedGlyph = &m_Glyphs[LoadedKey];

	// Build an array with all used glyphs
	FArray<FCachedGlyph*> GlyphArray;
	GlyphArray.Reserve(m_Glyphs.GetNum());

	for (It = m_Glyphs.GetIterator(); It.IsValid(); ++It)
		GlyphArray.PushBack(&*It);

	// Sort used glyphs on size
	GlyphArray.Sort(GlyphCompare);

	FBitmap NewBitmap;
	NewBitmap.Create(m_Bitmap.GetFormat(), m_Bitmap.GetWidth(), m_Bitmap.GetHeight());
	NewBitmap.ClearToBlack();

	m_Packer.Reset(new FAtlasPacker(NewBitmap.GetDimensions()));

	// Try packing all sorted glyphs, begin with the largest
	FArray<ivec2> GlyphPositions;
	GlyphPositions.Reserve(GlyphArray.GetNum());

	for (int i = GlyphArray.GetNum(); i--;)
	{
		FCachedGlyph* pGlyph = GlyphArray[i];
		const ivec2 GlyphDimensions = pGlyph->GetDimensions();

		if (GlyphDimensions.x > 0 && GlyphDimensions.y > 0)
		{
			ivec2 GlyphPosition;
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
		const ivec2 GlyphDimensions = pGlyph->GetDimensions();

		if (GlyphDimensions.x > 0 && GlyphDimensions.y > 0)
		{
			const ivec2 GlyphPosition = GlyphPositions.PopBack();

			if (pGlyph == pCurrentCachedGlyph)
				GlyphBlit(LoadedGlyph, NewBitmap, GlyphPosition);
			else
				m_Bitmap.Blit(NewBitmap, ivec2(pGlyph->m_MinUV), GlyphPosition, GlyphDimensions);

			pGlyph->m_MinUV = FVector2<int16>(GlyphPosition);
			pGlyph->m_MaxUV = FVector2<int16>(GlyphPosition + GlyphDimensions);
		}
	}

	m_Bitmap = NewBitmap;

	// The entire texture layout changed
	m_bRequiresFullUpload = true;
	m_DirtyRects.Clear();

	return true;
}
