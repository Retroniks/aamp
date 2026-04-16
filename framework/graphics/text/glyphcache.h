// ----------------------------------------------------------------
// File: glyphcache.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/container/flatmap.h>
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
	int16 m_AdvanceX = 0;
};

// ----------------------------------------------------------------
// Class:		FGlyphCache
// Description:	N/A
// ----------------------------------------------------------------
class FGlyphCache
{
	typedef FFlatMap<uint64, FCachedGlyph> LGlyphMap;

public:
	// Construct glyph cache
	FGlyphCache();
	// Destruct glyph cache
	~FGlyphCache();

	// Create glyph cache. Width and Height must be power-of-two
	void Create(FGpuContext* pContext, int Width, int Height);
	// Cache a glyph return a reference to it
	const FCachedGlyph& CacheGlyph(const FFont* pFont, uint32 Char);
	// Rebuilds the texture if needed
	void BuildTexture();
	// Returns the glyph cache texture
	FGpuTexture* GetTexture() { return m_Texture.GetPtr(); }

private:
	// Repack all glyphs in sorted order
	bool RepackAllGlyphs(uint64 LoadedKey, const FGlyph& LoadedGlyph);

private:
	// GPU context for texture creation
	FGpuContext* m_pContext;
	// True if m_Texture needs to be updated
	bool m_bStale;
	// Current local frame number
	uint32 m_Frame;
	// Bitmap containing packed glyph images
	FBitmap m_Bitmap;
	// All cached glyphs
	LGlyphMap m_Glyphs;
	// Texture version of m_Bitmap
	FUniquePtr<FGpuTexture> m_Texture;
	// Glyph packer
	FUniquePtr<FAtlasPacker> m_Packer;
};
