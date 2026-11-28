// ----------------------------------------------------------------
// File: font.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/container/string.h>

class FBitmap;
class FReader;
class FTypeFace;

// ----------------------------------------------------------------
// Enum:		FFontHinting
// Description:	N/A
// ----------------------------------------------------------------
enum class FFontHinting
{
	NONE,
	NORMAL,
	LIGHT,
};

// ----------------------------------------------------------------
// Class:		FFontMetrics
// Description:	N/A
// ----------------------------------------------------------------
struct FFontMetrics
{
	// Height to advance in a line break
	int16 m_Height;
	// Extra height between lines of a text
	int16 m_LineSpacing;
	// Height above the baseline
	int16 m_Ascender;
	// Height below the baseline
	int16 m_Descender;
	// A measured ascender and not read from the font file
	int16 m_VisualAscender;
	// Caret size above the baseline
	int16 m_CaretAscender;
	// Caret size below the baseline
	int16 m_CaretDescender;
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
	// Horizontal offset
	int16 m_OffsetX;
	// Vertical offset
	int16 m_OffsetY;
	// Data format
	LFormat m_Format;
	// Width to advance in a text flow (fractional pixels)
	float32 m_AdvanceX;
	// Data pointer
	uint8* m_pBitmap;
};

// ----------------------------------------------------------------
// Class:		FFont
// Description:	N/A
// ----------------------------------------------------------------
class FFont
{
public:
	// Construct empty font
	FFont() = default;
	// Construct font from typeface, size and hinting mode
	FFont(const FSharedPtr<FTypeFace>& TypeFace, int Size, FFontHinting Hinting = FFontHinting::NORMAL);

	// Load glyph bitmap data at the given sub-pixel phase
	bool LoadGlyph(uint32 Char, FGlyph&, int SubpixelPhase) const;
	// Raster a string as an image
	bool RasterString(const FString&, FBitmap& rDest);

	// Returns the effective nominal size
	int GetSize() const { return m_Size; }
	// Returns the font hinting mode
	FFontHinting GetHinting() const { return m_Hinting; }
	// Returns kerning value given two character codes
	int GetKerning(uint32 CharLeft, uint32 Char) const;
	// Returns the sub-pixel phase for a given horizontal position
	int GetSubpixelPhase(float PositionX) const;
	// Returns the font metrics
	const FFontMetrics& GetMetrics() const { return m_Metrics; }
	// Sets the extra height between lines of a text
	void SetLineSpacing(int LineSpacing) { m_Metrics.m_LineSpacing = int16(LineSpacing); }
	// Returns a key describing a character glyph at a given sub-pixel phase in this font
	uint64 GetGlyphKey(uint32 Char, int SubpixelPhase) const;
	// Returns the typeface, size and hinting identity without looking up a glyph
	uint32 GetCacheKey() const;
	// Returns the number of sub-pixel phases used by this font (1 for bitmap/strike fonts, 4 for outline fonts)
	int GetSubpixelPhases() const { return m_SubpixelPhases; }
	// Returns the typeface
	const FSharedPtr<FTypeFace>& GetTypeFace() const { return m_TypeFace; }

private:
	// Restore the size of the shared FreeType face
	bool ApplyFaceSize() const;
	// Enlarge glyph pixels and metrics by the bitmap scale multiplier
	void ScaleBitmapGlyph(FGlyph& rGlyph) const;

private:
	FSharedPtr<FTypeFace> m_TypeFace;
	FFontMetrics m_Metrics = {};
	FFontHinting m_Hinting = FFontHinting::NORMAL;
	int m_Size = 0;
	int m_SubpixelPhases = 0;
	int m_iBitmapStrike = -1;
	int m_BitmapScale = 1;
	bool m_bHasKerning = false;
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
	FSharedPtr<FFont> GetFont(int Size, FFontHinting Hinting = FFontHinting::NORMAL) const;
	// Returns the recommended number of sub-pixel phases for the given size
	int GetRecommendedSubpixelPhases(int Size) const;

private:
	FString m_Name;
	struct FTypeFacePrivateData* m_pPrivateData;
	static uint16 ms_NextUniqueId;
	uint16 m_UniqueId;
};
