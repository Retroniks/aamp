// ----------------------------------------------------------------
// File: glyphcache.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/container/array.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/util/atlaspacker.h>

class FFont;
class FGpuContext;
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
	using LGlyphMap = FFlatMap<uint64, FCachedGlyph>;

	struct LDirtyRect
	{
		ivec2 m_Position;
		ivec2 m_Dimensions;
	};

public:
	// Create glyph cache. Width and Height must be power-of-two
	void Create(FGpuContext* pContext, int Width, int Height);
	// Cache a glyph at the given sub-pixel phase and return a reference to it
	const FCachedGlyph& CacheGlyph(const FFont* pFont, uint32 Char, int SubpixelPhase);
	// Uploads any pending dirty regions to the GPU texture
	void UpdateTexture();
	// Returns the glyph cache texture
	FGpuTexture* GetTexture() { return m_Texture.GetPtr(); }
	// Returns atlas occupancy in range [0,100]
	int GetOccupancyPercent() const;

private:
	// Repack all glyphs in sorted order
	bool RepackAllGlyphs(uint64 LoadedKey, const FGlyph& LoadedGlyph);

private:
	// GPU context for texture uploads
	FGpuContext* m_pContext = nullptr;
	// Bitmap containing packed glyph images
	FBitmap m_Bitmap;
	// All cached glyphs
	LGlyphMap m_Glyphs;
	// Texture version of m_Bitmap
	FUniquePtr<FGpuTexture> m_Texture;
	// Glyph packer
	FUniquePtr<FAtlasPacker> m_Packer;
	// Sub-regions of m_Bitmap that have been modified since the last UpdateTexture call
	FArray<LDirtyRect> m_DirtyRects;
	// Current local frame number
	uint32 m_Frame = 0;
	// True if the entire texture contents changed
	bool m_bRequiresFullUpload = false;
};
