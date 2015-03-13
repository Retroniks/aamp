// ----------------------------------------------------------------
// File: font.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once
						
#include <framework/base/class.h>
#include <framework/base/math/vec2.h>
#include <framework/base/containers/map.h>

class FBitmap;
class FString;
class FTypeFace;
class FInputStream;

// ----------------------------------------------------------------
// Class:		FFontMetrics
// Description: N/A
// ----------------------------------------------------------------
struct FFontMetrics
{
	// Height to advance in a line break
	int16 m_Height;
	// Height above the baseline
	int16 m_Ascender;
	// Height below the baseline
	int16 m_Descender;
	// A measured ascender and not read from the font file
	int16 m_VisualAscender;
};

// ----------------------------------------------------------------
// Class:		FGlyph
// Description: N/A
// ----------------------------------------------------------------
struct FGlyph
{
	// Bytes per row
	int16 m_Pitch;
	// Width in pixels
	int16 m_Width;
	// Height in pixels
	int16 m_Height;
	// Width to advance in a text flow
	int16 m_AdvanceX;
	// Position offset
	FVector2<int16> m_Offset;
	// Data
	uint8* m_pBitmap;
};

// ----------------------------------------------------------------
// Class:		FFont
// Description: N/A
// ----------------------------------------------------------------
class FFont
{
public:
	// Construct empty font
	FFont() : m_Size(0) { }
	// Construct font from typeface and size
	FFont(const FSharedPtr<FTypeFace>& TypeFace, int Size);

	// Load glyph bitmap data
	bool LoadGlyph(uint32 Char, FGlyph&) const;
	// Raster a string as an image
	bool RasterString(const FString&, FBitmap& rDest);

	// Returns the font size
	int GetSize() const { return m_Size; }
	// Returns kerning value given two glyphs
	int GetKerning(uint32 iGlyphLeft, uint32 iGlyph) const;
	// Returns the font metrics
	const FFontMetrics& GetMetrics() const { return m_Metrics; }
	// Returns a key describing a character glyph in this font
	uint64 GetGlyphKey(uint32 Char) const;
	// Returns the typeface
	const FSharedPtr<FTypeFace>& GetTypeFace() const { return m_TypeFace; }

private:
	FSharedPtr<FTypeFace> m_TypeFace;
	FFontMetrics m_Metrics;
	int m_Size;
};

// ----------------------------------------------------------------
// Class:		FTypeFace
// Description: N/A
// ----------------------------------------------------------------
class FTypeFace : public FClass
{
	F_CLASS_DECLARE(FTypeFace, FClass);

	friend class FFont; // Not nice but these classes are so nested together because of freetype
	typedef FMap< uint32, FSharedPtr<FFont> > LFontMap;

public:
	FTypeFace();
	~FTypeFace();

	// Load from stream
	bool Load(FInputStream&);
	// Returns a specific font from this typeface
	FSharedPtr<FFont> GetFont(int Size) const;

private:
	mutable LFontMap m_FontCache;
	struct FTypeFacePrivateData* m_pPrivateData;
	static uint16 ms_NextUniqueId;
	uint16 m_UniqueId;
};
