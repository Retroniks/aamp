// ----------------------------------------------------------------
// File: glyphcache.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/array.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/util/atlaspacker.h>

class FFont;
class FGpuContext;
class FStringView;
struct FGlyph;

// ----------------------------------------------------------------
// Class:		FCachedGlyph
// Description:	N/A
// ----------------------------------------------------------------
struct FCachedGlyph
{
	// Returns glyph dimension
	ivec2 GetDimensions() const { return ivec2(m_MaxUV - m_MinUV); }

	// Top-left texture coordinate
	FVector2<int16> m_MinUV;
	// Bottom-right texture coordinate
	FVector2<int16> m_MaxUV;
	// Position offset
	FVector2<int16> m_Offset;
	// Last frame this glyph was used
	uint32 m_FrameTouched = 0;
	// Width to advance in a text flow
	float32 m_AdvanceX = 0.0f;
};

// ----------------------------------------------------------------
// Class:		FGlyphCache
// Description:	N/A
// ----------------------------------------------------------------
class FGlyphCache
{
	// Longest string in bytes that fits in a cache key
	static constexpr int MAX_CACHED_TEXT_BYTES = 8;

	struct LCacheKey
	{
		// Glyph key for glyphs or the string bytes for strings
		uint64 m_Data = 0;
		// Zero for glyph keys, bit 32 plus the font identity for string keys
		uint64 m_Font = 0;

		bool operator == (const LCacheKey&) const = default;
	};

	struct LDirtyRect
	{
		// Top-left position in the bitmap
		ivec2 m_Position;
		// Size of the modified region
		ivec2 m_Dimensions;
	};

public:
	// Remove all cached entries
	void Clear();
	// Create the atlas page and an overflow page below it in one texture. Width and Height are the power-of-two page dimensions
	void Create(FGpuContext* pContext, int Width, int Height);
	// Uploads any pending dirty regions to the GPU texture and repacks the atlas after an overflow
	void UpdateTexture();
	// Returns the glyph cache texture
	FGpuTexture* GetTexture() { return m_Texture.GetPtr(); }
	// Returns atlas page occupancy in range [0,100]
	int GetOccupancyPercent() const;
	// Cache a glyph at the given sub-pixel phase and return a reference to it
	const FCachedGlyph& CacheGlyph(const FFont* pFont, uint32 Char, int SubpixelPhase);
	// Cache a short single-line string as one glyph, or return nullptr when ordinary glyph drawing is needed
	const FCachedGlyph* CacheText(const FFont* pFont, const FStringView& Text);

private:
	// Find a glyph or string and mark it as used in the current frame
	FCachedGlyph* FindEntry(const LCacheKey& Key);
	// Allocate an atlas rectangle in the atlas page, or in the overflow page if allowed
	FCachedGlyph* AllocateEntry(const LCacheKey& Key, const ivec2& Dimensions, bool bAllowOverflow);
	// Remove the entries unused in the last frame and pack the rest into the atlas page, largest first
	void Repack();

private:
	// Bitmap containing the atlas page with the overflow page below it
	FBitmap m_Bitmap;
	// Shared lookup for individual glyphs and composed strings
	FHashMap<LCacheKey, FCachedGlyph> m_Entries;
	// Sub-regions of m_Bitmap that have been modified since the last UpdateTexture call
	FArray<LDirtyRect> m_DirtyRects;
	// Packers of the atlas page and the overflow page
	FUniquePtr<FAtlasPacker> m_aPackers[2];
	// Texture version of m_Bitmap
	FUniquePtr<FGpuTexture> m_Texture;
	// GPU context for texture uploads
	FGpuContext* m_pContext = nullptr;
	// Returned when a glyph doesn't fit, to keep the layout metrics without a bitmap
	FCachedGlyph m_UncachedGlyph;
	// Size of each page
	ivec2 m_PageDimensions;
	// Current local frame number
	uint32 m_Frame = 0;
	// Number of failed allocations, used to detect a string layout that lost a glyph
	uint32 m_nAllocationFailures = 0;
	// True if the cache full error has been logged this frame
	bool m_bReportedFull = false;
	// True if the entire texture contents changed
	bool m_bRequiresFullUpload = false;
	// True if the next UpdateTexture call should repack the atlas
	bool m_bRepackPending = false;
	// True if the overflow page holds entries
	bool m_bOverflowUsed = false;
	// True if a string didn't fit this frame, so other strings are drawn as glyphs without trying
	bool m_bTextFull = false;
};
