// ----------------------------------------------------------------
// File: font.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/math/vec2.h>
#include <framework/base/container/string.h>

class FBitmap;
class FTypeFace;
class FReader;

// ----------------------------------------------------------------
// Class:		FFontMetrics
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
struct FGlyph
{
	// Pixel format of glyph bitmap
	enum LFormat : uint16
	{
		FORMAT_GRAY, // 8-bit gray (1 byte per pixel)
		FORMAT_MONO, // 1-bit mono (1 bit per pixel)
	};

	// Bytes per row
	int16 m_Pitch;
	// Width in pixels
	int16 m_Width;
	// Height in pixels
	int16 m_Height;
	// Data format
	LFormat m_Format;
	// Data pointer
	uint8* m_pBitmap;
	// Width to advance in a text flow (fractional pixels)
	float32 m_AdvanceX;
	// Position offset
	FVector2<int16> m_Offset;
};

// ----------------------------------------------------------------
// Class:		FFont
// Description:	N/A
// ----------------------------------------------------------------
class FFont
{
public:
	// Construct empty font
	FFont() : m_Size(0) { }
	// Construct font from typeface and size
	FFont(const FSharedPtr<FTypeFace>& TypeFace, int Size);

	// Load glyph bitmap data at the given sub-pixel phase
	bool LoadGlyph(uint32 Char, FGlyph&, int SubpixelPhase) const;
	// Raster a string as an image
	bool RasterString(const FString&, FBitmap& rDest);

	// Returns the font size
	int GetSize() const { return m_Size; }
	// Returns kerning value given two glyphs
	int GetKerning(uint32 iGlyphLeft, uint32 iGlyph) const;
	// Returns the sub-pixel phase for a given horizontal position
	int GetSubpixelPhase(float PositionX) const;
	// Returns the font metrics
	const FFontMetrics& GetMetrics() const { return m_Metrics; }
	// Returns a key describing a character glyph at a given sub-pixel phase in this font
	uint64 GetGlyphKey(uint32 Char, int SubpixelPhase) const;
	// Returns the number of sub-pixel phases used by this font (1 for bitmap/strike fonts, 4 for outline fonts)
	int GetSubpixelPhases() const { return m_SubpixelPhases; }
	// Returns the typeface
	const FSharedPtr<FTypeFace>& GetTypeFace() const { return m_TypeFace; }

private:
	FSharedPtr<FTypeFace> m_TypeFace;
	FFontMetrics m_Metrics;
	int m_Size;
	int m_SubpixelPhases;
};

// ----------------------------------------------------------------
// Class:		FTypeFace
// Description:	N/A
// ----------------------------------------------------------------
class FTypeFace : public FClass
{
	F_CLASS_DECLARE(FTypeFace, FClass);

	friend class FFont; // Not nice but these classes are so nested together because of freetype

public:
	FTypeFace();
	~FTypeFace();

	// Load from stream
	bool Load(FReader&);
	// Returns the name of this typeface
	const FString& GetName() const { return m_Name; }
	// Returns a specific font from this typeface
	FSharedPtr<FFont> GetFont(int Size) const;
	// Returns the recommended number of sub-pixel phases for the given size
	int GetRecommendedSubpixelPhases(int Size) const;

private:
	FString m_Name;
	struct FTypeFacePrivateData* m_pPrivateData;
	static uint16 ms_NextUniqueId;
	uint16 m_UniqueId;
};
