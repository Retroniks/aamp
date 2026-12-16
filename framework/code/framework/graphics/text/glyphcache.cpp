// ----------------------------------------------------------------
// File: glyphcache.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/math/math.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_transfer.h>
#include "glyphcache.h"
#include "textprocessor.h"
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
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FGlyphCache::Clear()
{
	m_Bitmap.ClearToBlack();
	m_aPackers[0].Reset(new FAtlasPacker(ivec2(0, 0), m_PageDimensions));
	m_aPackers[1].Reset(new FAtlasPacker(ivec2(0, m_PageDimensions.y), m_PageDimensions));

	m_Entries.Clear();
	m_DirtyRects.Clear();
	m_bReportedFull = false;
	m_bRequiresFullUpload = true;
	m_bRepackPending = false;
	m_bOverflowUsed = false;
	m_bTextFull = false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FGlyphCache::Create(FGpuContext* pContext, int Width, int Height)
{
	F_ASSERT(FMath::IsPowerOfTwo(Width) && FMath::IsPowerOfTwo(Height));
	F_ASSERT(Width <= F_GPU_MAX_TEXTURE_SIZE && Height * 2 <= F_GPU_MAX_TEXTURE_SIZE);

	m_pContext = pContext;
	m_UncachedGlyph = {};
	m_Frame = 0;
	m_nAllocationFailures = 0;

	// Create image with the overflow page below the atlas page
	m_PageDimensions = ivec2(Width, Height);
	m_Bitmap.Create(FBitmap::FMT_R8_LINEAR, Width, Height * 2);

	// Reset state
	Clear();

	// Create the GPU texture once with no initial data; content is populated via uploads
	FGpuTextureDesc Desc;
	Desc.m_Format = F_GPU_TEXTURE_FORMAT_R8;
	Desc.m_Width = uint16(m_Bitmap.GetWidth());
	Desc.m_Height = uint16(m_Bitmap.GetHeight());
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
		// Initial upload, repack or too many dirty rects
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

	// The geometry of this frame is built before this call and the upload copies the bitmap,
	// so entries can move now. The next frame sees the new texture coordinates and a full upload
	if (m_bRepackPending)
		Repack();

	m_DirtyRects.Clear();
	m_Frame++;
	m_bReportedFull = false;
	m_bTextFull = false;
}

// ----------------------------------------------------------------
// Function:	GetOccupancyPercent
// Description:	N/A
// ----------------------------------------------------------------
int FGlyphCache::GetOccupancyPercent() const
{
	const int64 PageArea = int64(m_PageDimensions.x) * m_PageDimensions.y;
	if (PageArea <= 0)
		return 0;

	int64 UsedArea = 0;
	for (auto It = m_Entries.GetIterator(); It.IsValid(); ++It)
	{
		const ivec2 Dimensions = It->GetDimensions();
		UsedArea += Dimensions.x * Dimensions.y;
	}

	// Entries in the overflow page can take it past 100 until the next repack
	return int(FMin(100 * UsedArea / PageArea, int64(100)));
}

// ----------------------------------------------------------------
// Function:	CacheGlyph
// Description:	N/A
// ----------------------------------------------------------------
const FCachedGlyph& FGlyphCache::CacheGlyph(const FFont* pFont, uint32 Char, int SubpixelPhase)
{
	const LCacheKey Key = { pFont->GetGlyphKey(Char, SubpixelPhase), 0 };
	FCachedGlyph* pGlyph = FindEntry(Key);
	if (pGlyph != nullptr)
		return *pGlyph;

	FGlyph LoadedGlyph = {};
	pFont->LoadGlyph(Char, LoadedGlyph, SubpixelPhase);
	const ivec2 Dimensions(LoadedGlyph.m_Width, LoadedGlyph.m_Height);
	pGlyph = AllocateEntry(Key, Dimensions, true);
	if (pGlyph == nullptr)
	{
		// Both pages are full in one frame, so the atlas is too small. Keep the layout correct without a bitmap
		m_UncachedGlyph = {};
		m_UncachedGlyph.m_Offset = FVector2<int16>(LoadedGlyph.m_OffsetX, LoadedGlyph.m_OffsetY);
		m_UncachedGlyph.m_AdvanceX = LoadedGlyph.m_AdvanceX;
		if (!m_bReportedFull)
		{
			FLog::Error("[FGlyphCache] Cache is full");
			m_bReportedFull = true;
		}

		return m_UncachedGlyph;
	}

	pGlyph->m_Offset = FVector2<int16>(LoadedGlyph.m_OffsetX, LoadedGlyph.m_OffsetY);
	pGlyph->m_AdvanceX = LoadedGlyph.m_AdvanceX;
	if (Dimensions.x > 0 && Dimensions.y > 0)
	{
		const ivec2 Position(pGlyph->m_MinUV);
		GlyphBlit(LoadedGlyph, m_Bitmap, Position);
		m_DirtyRects.PushBack({ Position, Dimensions });
	}

	return *pGlyph;
}

// ----------------------------------------------------------------
// Function:	CacheText
// Description:	Compose the glyphs of a string into one atlas image
// ----------------------------------------------------------------
const FCachedGlyph* FGlyphCache::CacheText(const FFont* pFont, const FStringView& Text)
{
	if (Text.GetLength() < 2 || Text.GetLength() > MAX_CACHED_TEXT_BYTES)
		return nullptr;

	LCacheKey Key;
	Key.m_Font = (uint64(1) << 32) | pFont->GetCacheKey();
	for (int i = 0; i < Text.GetLength(); i++)
	{
		const uint8 Byte = uint8(Text[i]);
		if (Byte < 32 || Byte == 127)
			return nullptr;
		Key.m_Data |= uint64(Byte) << (i * 8);
	}

	FCachedGlyph* pGlyph = FindEntry(Key);
	if (pGlyph != nullptr)
		return pGlyph;
	if (m_bTextFull)
		return nullptr;

	// Lay out the glyphs wide enough that none is ignored past the layout width, which also measures the string
	const uint32 nFailures = m_nAllocationFailures;
	FArray<FTextProcessor::LTextGeometry> TextGeometry;
	FTextProcessor Processor;
	Processor.Initialize(this);
	const FRect<int> LayoutRect = FRect<int>::SizeConstruct(ivec2(FNumericLimits<int16>::GetMax(), pFont->GetMetrics().m_Height));
	const ivec2 Measure = Processor.BuildGeometry(LayoutRect, Text, pFont, 0, TextGeometry);
	if (m_nAllocationFailures != nFailures)
		return nullptr;

	ivec2 Min(0, 0);
	ivec2 Max(0, 0);
	if (TextGeometry.IsNonEmpty())
	{
		Min = ivec2(TextGeometry[0].m_Min);
		Max = ivec2(TextGeometry[0].m_Max);
		for (const FTextProcessor::LTextGeometry& Geometry : TextGeometry)
		{
			Min.x = FMin(Min.x, int(Geometry.m_Min.x));
			Min.y = FMin(Min.y, int(Geometry.m_Min.y));
			Max.x = FMax(Max.x, int(Geometry.m_Max.x));
			Max.y = FMax(Max.y, int(Geometry.m_Max.y));
		}
	}

	// Strings never use the overflow page, so they can't take space a glyph needs
	const ivec2 Dimensions = Max - Min;
	pGlyph = AllocateEntry(Key, Dimensions, false);
	if (pGlyph == nullptr)
	{
		m_bTextFull = true;
		m_bRepackPending = true;

		return nullptr;
	}

	// The measured width is kept as the advance, which BuildGeometry returns as the measure
	const ivec2 Position(pGlyph->m_MinUV);
	pGlyph->m_AdvanceX = float32(Measure.x);
	pGlyph->m_Offset = FVector2<int16>(Min);

	uint8* pBitmap = static_cast<uint8*>(m_Bitmap.GetDataPtr());
	const int Pitch = m_Bitmap.GetPitch();
	for (const FTextProcessor::LTextGeometry& Geometry : TextGeometry)
	{
		const ivec2 Src(Geometry.m_MinUV);
		const ivec2 Size = ivec2(Geometry.m_MaxUV) - Src;
		const ivec2 Dst = Position + ivec2(Geometry.m_Min) - Min;
		for (int y = 0; y < Size.y; y++)
		{
			const uint8* pSrc = pBitmap + (Src.y + y) * Pitch + Src.x;
			uint8* pDst = pBitmap + (Dst.y + y) * Pitch + Dst.x;
			for (int x = 0; x < Size.x; x++)
				pDst[x] = uint8(pSrc[x] + ((255 - pSrc[x]) * pDst[x] + 127) / 255);
		}
	}
	if (Dimensions.x > 0 && Dimensions.y > 0)
		m_DirtyRects.PushBack({ Position, Dimensions });

	return pGlyph;
}

// ----------------------------------------------------------------
// Function:	FindEntry
// Description:	N/A
// ----------------------------------------------------------------
FCachedGlyph* FGlyphCache::FindEntry(const LCacheKey& Key)
{
	auto It = m_Entries.Find(Key);
	if (!It.IsValid())
		return nullptr;

	It->m_FrameTouched = m_Frame;

	return &*It;
}

// ----------------------------------------------------------------
// Function:	AllocateEntry
// Description:	N/A
// ----------------------------------------------------------------
FCachedGlyph* FGlyphCache::AllocateEntry(const LCacheKey& Key, const ivec2& Dimensions, bool bAllowOverflow)
{
	// Zero-area entries have no bitmap and need no packing
	ivec2 Position(0, 0);
	if (Dimensions.x > 0 && Dimensions.y > 0 && !m_aPackers[0]->Pack(Dimensions, Position))
	{
		if (!bAllowOverflow || !m_aPackers[1]->Pack(Dimensions, Position))
		{
			m_nAllocationFailures++;
			return nullptr;
		}

		// Entries used this frame can't move until it has been drawn, so repack after that
		m_bOverflowUsed = true;
		m_bRepackPending = true;
	}

	FCachedGlyph& rGlyph = m_Entries[Key];
	rGlyph.m_FrameTouched = m_Frame;
	rGlyph.m_MinUV = FVector2<int16>(Position);
	rGlyph.m_MaxUV = FVector2<int16>(Position + Dimensions);

	return &rGlyph;
}

// ----------------------------------------------------------------
// Function:	Repack
// Description:	N/A
// ----------------------------------------------------------------
void FGlyphCache::Repack()
{
	struct LEntry
	{
		LCacheKey m_Key;
		FCachedGlyph* m_pGlyph;
	};

	m_bRepackPending = false;

	// Remove entries unused in the frame just drawn
	const int nEntries = m_Entries.GetNum();
	for (auto It = m_Entries.GetIterator(); It.IsValid();)
	{
		if (It->m_FrameTouched < m_Frame)
			It = m_Entries.Remove(It);
		else
			++It;
	}

	// Packing again only helps if space was freed or the overflow page must be emptied
	if (m_Entries.GetNum() == nEntries && !m_bOverflowUsed)
		return;

	// Sort the entries with a bitmap largest first, which wastes less space
	FArray<LEntry> Entries;
	Entries.Reserve(m_Entries.GetNum());
	for (auto It = m_Entries.GetIterator(); It.IsValid(); ++It)
	{
		const ivec2 Dimensions = It->GetDimensions();
		if (Dimensions.x > 0 && Dimensions.y > 0)
			Entries.PushBack({ It.GetKey(), &*It });
	}
	Entries.Sort([](const LEntry& Entry0, const LEntry& Entry1, void*)
	{
		const ivec2 Dimensions0 = Entry0.m_pGlyph->GetDimensions();
		const ivec2 Dimensions1 = Entry1.m_pGlyph->GetDimensions();

		return Dimensions0.x * Dimensions0.y > Dimensions1.x * Dimensions1.y;
	});

	// Copy into a new bitmap so that moved entries can't overwrite each other
	FBitmap NewBitmap;
	NewBitmap.Create(m_Bitmap.GetFormat(), m_Bitmap.GetWidth(), m_Bitmap.GetHeight());
	NewBitmap.ClearToBlack();
	m_aPackers[0].Reset(new FAtlasPacker(ivec2(0, 0), m_PageDimensions));
	m_aPackers[1].Reset(new FAtlasPacker(ivec2(0, m_PageDimensions.y), m_PageDimensions));

	FArray<LCacheKey> DroppedKeys;
	bool bDroppedGlyph = false;
	for (const LEntry& Entry : Entries)
	{
		FCachedGlyph* pGlyph = Entry.m_pGlyph;
		const ivec2 Dimensions = pGlyph->GetDimensions();
		ivec2 Position;
		if (m_aPackers[0]->Pack(Dimensions, Position))
		{
			m_Bitmap.Blit(NewBitmap, ivec2(pGlyph->m_MinUV), Position, Dimensions);
			pGlyph->m_MinUV = FVector2<int16>(Position);
			pGlyph->m_MaxUV = FVector2<int16>(Position + Dimensions);
		}
		else
		{
			DroppedKeys.PushBack(Entry.m_Key);
			if (Entry.m_Key.m_Font == 0)
				bDroppedGlyph = true;
		}
	}

	// Entries that don't fit are created again when they are used
	for (const LCacheKey& Key : DroppedKeys)
		m_Entries.Remove(Key);
	if (bDroppedGlyph)
		FLog::Warning("[FGlyphCache] The glyphs of one frame don't fit in the atlas page");

	m_Bitmap = FMove(NewBitmap);
	m_bOverflowUsed = false;
	m_bRequiresFullUpload = true;
}
