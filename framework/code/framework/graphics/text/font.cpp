// ----------------------------------------------------------------
// File: font.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

// FreeType 2
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H

#include <framework/base/io/serialize.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/container/string.h>
#include <framework/base/math/math.h>
#include "font.h"

static FT_Library g_FTLibrary;
struct FFreeTypeInitializer
{
public:
	FFreeTypeInitializer()
	{
		F_VERIFY( FT_Init_FreeType(&g_FTLibrary) == 0 );
	}
	~FFreeTypeInitializer()
	{
		FT_Done_FreeType(g_FTLibrary);
	}
} g_FTInitializer;

#define FT_VERIFY(x) F_VERIFY_MSG((x) == 0, #x)

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FTypeFacePrivateData
{
	FT_Face m_FTFace;
	FMemoryWriter m_Data;
	FArray<uint8> m_GlyphBitmap;
};

uint16 FTypeFace::ms_NextUniqueId = 0;

// ----------------------------------------------------------------
// Function:	FTypeFace
// Description:	N/A
// ----------------------------------------------------------------
FTypeFace::FTypeFace()
{
	m_pPrivateData = nullptr;
	m_UniqueId = ms_NextUniqueId++;
}

// ----------------------------------------------------------------
// Function:	~FTypeFace
// Description:	N/A
// ----------------------------------------------------------------
FTypeFace::~FTypeFace()
{
	if (m_pPrivateData)
	{
		FT_Done_Face(m_pPrivateData->m_FTFace);
		delete m_pPrivateData;
	}
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
bool FTypeFace::Load(FReader& rReader)
{
	F_ASSERT_MSG(m_pPrivateData == nullptr, "Type face already loaded");

	if (!rReader.IsReady())
		return false;

	m_Name = rReader.GetSourceName();
	m_pPrivateData = new FTypeFacePrivateData;
	m_pPrivateData->m_Data << rReader;

	return !FT_New_Memory_Face(g_FTLibrary, m_pPrivateData->m_Data.GetPtr(), (FT_Long)m_pPrivateData->m_Data.GetSize(), 0, &m_pPrivateData->m_FTFace);
}

// ----------------------------------------------------------------
// Function:	GetFont
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FFont> FTypeFace::GetFont(int Size, FFontHinting Hinting) const
{
	if (m_pPrivateData)
		return FSharedPtr<FFont>(new FFont(GetThis(), Size, Hinting));
	else
		return FSharedPtr<FFont>();
}

// ----------------------------------------------------------------
// Function:	GetRecommendedSubpixelPhases
// Description:	N/A
// ----------------------------------------------------------------
int FTypeFace::GetRecommendedSubpixelPhases(int Size) const
{
	const FT_Face FTFace = m_pPrivateData->m_FTFace;

	if (!FT_IS_SCALABLE(FTFace))
		return 1;

	if (FT_HAS_FIXED_SIZES(FTFace))
	{
		for (int i = 0; i < FTFace->num_fixed_sizes; ++i)
		{
			const FT_Bitmap_Size& Strike = FTFace->available_sizes[i];
			if (Strike.height == Size || (Strike.y_ppem >> 6) == Size)
				return 1;
		}
	}

	return 4;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FFont
// Description:	N/A
// ----------------------------------------------------------------
FFont::FFont(const FSharedPtr<FTypeFace>& TypeFace, int Size, FFontHinting Hinting) : m_TypeFace(TypeFace), m_Hinting(Hinting), m_Size(Size)
{
	const FT_Face FTFace = m_TypeFace->m_pPrivateData->m_FTFace;
	if (!FT_IS_SCALABLE(FTFace))
	{
		int BestDistance = 0;
		for (int i = 0; i < FTFace->num_fixed_sizes; i++)
		{
			const int NativeSize = int((FTFace->available_sizes[i].y_ppem + 32) >> 6);
			if (NativeSize <= 0)
				continue;

			const int Scale = FMax(1, FMath::DivideRound(Size, NativeSize));
			const int EffectiveSize = NativeSize * Scale;
			const int Distance = FMath::Abs(EffectiveSize - Size);
			if (m_iBitmapStrike < 0 || Distance < BestDistance || (Distance == BestDistance && (Scale < m_BitmapScale || (Scale == m_BitmapScale && EffectiveSize < m_Size))))
			{
				m_iBitmapStrike = i;
				m_BitmapScale = Scale;
				m_Size = EffectiveSize;
				BestDistance = Distance;
			}
		}
	}

	if (!ApplyFaceSize())
		return;

	m_SubpixelPhases = TypeFace->GetRecommendedSubpixelPhases(Size);
	m_bHasKerning = FT_HAS_KERNING(FTFace);

	m_Metrics.m_Height = int16((FTFace->size->metrics.height >> 6) * m_BitmapScale);
	m_Metrics.m_Ascender = int16((FTFace->size->metrics.ascender >> 6) * m_BitmapScale);
	m_Metrics.m_Descender = int16((FTFace->size->metrics.descender >> 6) * m_BitmapScale);

	// Work out the visual ascender and caret size
	{
		bool bMetricsSet = false;

		// Try OS2 font table first
		const TT_OS2* pOS2 = (const TT_OS2*)FT_Get_Sfnt_Table(FTFace, FT_SFNT_OS2);
		if (pOS2 != nullptr && pOS2->sCapHeight > 0 && FTFace->units_per_EM > 0)
		{
			const auto Scale = float32(m_Size) / float32(FTFace->units_per_EM);
			m_Metrics.m_VisualAscender = int16(FMath::RoundToInt32(pOS2->sCapHeight * Scale));
			m_Metrics.m_CaretAscender = int16(FMath::RoundToInt32(pOS2->sTypoAscender * Scale));
			m_Metrics.m_CaretDescender = int16(FMath::RoundToInt32(pOS2->sTypoDescender * Scale));
			bMetricsSet = true;
		}

		if (!bMetricsSet)
		{
			// Fallback to glyph measurements
			FGlyph TestGlyph = {};

			LoadGlyph('H', TestGlyph, 0);
			m_Metrics.m_VisualAscender = -TestGlyph.m_OffsetY;
			m_Metrics.m_CaretAscender = m_Metrics.m_VisualAscender;

			LoadGlyph('j', TestGlyph, 0);
			m_Metrics.m_CaretAscender = FMax(m_Metrics.m_CaretAscender, int16(-TestGlyph.m_OffsetY));
			m_Metrics.m_CaretDescender = int16(-TestGlyph.m_Height - TestGlyph.m_OffsetY);
		}
	}
}

// ----------------------------------------------------------------
// Function:	LoadGlyph
// Description:	N/A
// ----------------------------------------------------------------
bool FFont::LoadGlyph(uint32 Char, FGlyph& rGlyph, int SubpixelPhase) const
{
	const FT_Face FTFace = m_TypeFace->m_pPrivateData->m_FTFace;

	rGlyph = {};

	if (!ApplyFaceSize())
		return false;

	// Apply sub-pixel phase shift (FT_Vector units are 1/64th of a pixel)
	FT_Matrix Identity = { 0x10000, 0, 0, 0x10000 };
	FT_Vector Delta = { FT_Pos(SubpixelPhase * 64 / m_SubpixelPhases), 0 };
	FT_Set_Transform(FTFace, &Identity, &Delta);

	// Build load flags from hinting mode
	FT_Int32 LoadFlags = FT_LOAD_RENDER;
	switch (m_Hinting)
	{
		case FFontHinting::NONE:
			LoadFlags = FT_LOAD_RENDER | FT_LOAD_NO_HINTING;
			break;
		case FFontHinting::NORMAL:
			LoadFlags = FT_LOAD_RENDER;
			break;
		case FFontHinting::LIGHT:
			LoadFlags = FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT;
			break;
	}

	// Load glyph
	if (!FT_VERIFY( FT_Load_Char(FTFace, Char, LoadFlags) ))
		return false;

	const FT_Bitmap& FTBitmap = FTFace->glyph->bitmap;
	if (FTBitmap.pixel_mode != FT_PIXEL_MODE_MONO && FTBitmap.pixel_mode != FT_PIXEL_MODE_GRAY)
	{
		FLog::Warning("Unsupported pixel mode %d for char %u in font %s", FTBitmap.pixel_mode, Char, m_TypeFace->GetName().GetPtr());
		return false;
	}

	rGlyph.m_Pitch = uint16(FTBitmap.pitch);
	rGlyph.m_Width = uint16(FTBitmap.width);
	rGlyph.m_Height = uint16(FTBitmap.rows);
	rGlyph.m_OffsetX = int16(FTFace->glyph->bitmap_left);
	rGlyph.m_OffsetY = int16(-FTFace->glyph->bitmap_top);
	rGlyph.m_Format = FTBitmap.pixel_mode == FT_PIXEL_MODE_MONO ? FGlyph::FORMAT_MONO : FGlyph::FORMAT_GRAY;
	rGlyph.m_pBitmap = FTBitmap.buffer;

	if (FTFace->glyph->linearHoriAdvance != 0)
		rGlyph.m_AdvanceX = float32(FTFace->glyph->linearHoriAdvance) / 65536.0f;
	else
		rGlyph.m_AdvanceX = float32(FTFace->glyph->advance.x) / 64.0f;

	if (m_BitmapScale > 1)
		ScaleBitmapGlyph(rGlyph);

	return true;
}

// ----------------------------------------------------------------
// Function:	RasterString
// Description:	N/A
// ----------------------------------------------------------------
/*
bool FFont::RasterString(const FString& Str, FBitmap& rDest)
{
	if (!CacheString(Str))
		return false;

	FFontGlyphInfo GlyphInfo;

	ivec2 ImageSize(0, 0);

	// Measure
	for (const char* pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphInfo(*pStr, Size, GlyphInfo);

		int GlyphWidth = GlyphInfo.m_MaxUV.x - GlyphInfo.m_MinUV.x;
		int GlyphHeight = GlyphInfo.m_MaxUV.y - GlyphInfo.m_MinUV.y;

		ImageSize.x += GlyphInfo.m_AdvanceX;
		ImageSize.y = FMax(ImageSize.y, GlyphHeight + GlyphInfo.m_Offset.y);
	}

	// Create image
	rDest.Create(FBitmap::FMT_R8_LINEAR, ImageSize.x, ImageSize.y);
	rDest.ClearToBlack();

	ivec2 GlyphPos(0, 0);

	for (const char* pStr = Str.GetPtr(); *pStr; pStr++)
	{
		GetGlyphInfo(*pStr, Size, GlyphInfo);

		m_CacheImage.Blit(rDest, GlyphInfo.m_MinUV, GlyphPos + GlyphInfo.m_Offset, GlyphInfo.m_MaxUV - GlyphInfo.m_MinUV);

		GlyphPos.x += GlyphInfo.m_AdvanceX;
	}
	return true;
}
*/

// ----------------------------------------------------------------
// Function:	GetKerning
// Description:	N/A
// ----------------------------------------------------------------
int FFont::GetKerning(uint32 CharLeft, uint32 Char) const
{
	if (m_bHasKerning)
	{
		if (!ApplyFaceSize())
			return 0;

		// FreeType wants glyph indices and not character codes
		const FT_Face FTFace = m_TypeFace->m_pPrivateData->m_FTFace;
		const FT_UInt iGlyphLeft = FT_Get_Char_Index(FTFace, CharLeft);
		const FT_UInt iGlyph = FT_Get_Char_Index(FTFace, Char);

		FT_Vector Delta;
		if (FT_Get_Kerning(FTFace, iGlyphLeft, iGlyph, FT_KERNING_DEFAULT, &Delta) != 0)
			return 0;

		return int(Delta.x >> 6) * m_BitmapScale;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	GetSubpixelPhase
// Description:	N/A
// ----------------------------------------------------------------
int FFont::GetSubpixelPhase(float PositionX) const
{
	return int(PositionX * m_SubpixelPhases) & (m_SubpixelPhases - 1);
}

// ----------------------------------------------------------------
// Function:	GetGlyphKey
// Description:	N/A
// ----------------------------------------------------------------
uint64 FFont::GetGlyphKey(uint32 Char, int SubpixelPhase) const
{
	const uint64 Size = m_Size;
	const uint64 iGlyph = FT_Get_Char_Index(m_TypeFace->m_pPrivateData->m_FTFace, Char);
	const uint64 TypeFaceId = m_TypeFace->m_UniqueId;

	// Bits 32-63: glyph index, bits 16-31: typeface ID
	// Bits 12-13: hinting mode (0-3), bits 0-11: size*phases+phase
	return (iGlyph << 32) | (TypeFaceId << 16) | (uint64(m_Hinting) << 12) | (Size * m_SubpixelPhases + SubpixelPhase);
}

// ----------------------------------------------------------------
// Function:	GetCacheKey
// Description:	N/A
// ----------------------------------------------------------------
uint32 FFont::GetCacheKey() const
{
	return uint32(m_TypeFace->m_UniqueId) << 16 | uint32(m_Hinting) << 12 | uint32(m_Size * m_SubpixelPhases);
}

// ----------------------------------------------------------------
// Function:	ApplyFaceSize
// Description:	N/A
// ----------------------------------------------------------------
bool FFont::ApplyFaceSize() const
{
	const FT_Face FTFace = m_TypeFace->m_pPrivateData->m_FTFace;
	if (m_iBitmapStrike >= 0)
		return FT_VERIFY(FT_Select_Size(FTFace, m_iBitmapStrike));
	else
		return FT_VERIFY(FT_Set_Pixel_Sizes(FTFace, 0, m_Size));
}

// ----------------------------------------------------------------
// Function:	ScaleBitmapGlyph
// Description:	N/A
// ----------------------------------------------------------------
void FFont::ScaleBitmapGlyph(FGlyph& rGlyph) const
{
	const FGlyph Source = rGlyph;

	rGlyph.m_Width = int16(rGlyph.m_Width * m_BitmapScale);
	rGlyph.m_Height = int16(rGlyph.m_Height * m_BitmapScale);
	rGlyph.m_OffsetX = int16(rGlyph.m_OffsetX * m_BitmapScale);
	rGlyph.m_OffsetY = int16(rGlyph.m_OffsetY * m_BitmapScale);
	rGlyph.m_AdvanceX *= m_BitmapScale;
	rGlyph.m_Pitch = rGlyph.m_Width;
	rGlyph.m_Format = FGlyph::FORMAT_GRAY;

	FArray<uint8>& rBitmap = m_TypeFace->m_pPrivateData->m_GlyphBitmap;
	rBitmap.SetNum(int(rGlyph.m_Width) * rGlyph.m_Height);

	for (int y = 0; y < rGlyph.m_Height; y++)
	{
		const uint8* pSrc = Source.m_pBitmap + (y / m_BitmapScale) * Source.m_Pitch;
		uint8* pDst = rBitmap.GetPtr() + y * rGlyph.m_Pitch;
		for (int x = 0; x < rGlyph.m_Width; x++)
		{
			const int SrcX = x / m_BitmapScale;
			pDst[x] = Source.m_Format == FGlyph::FORMAT_MONO ? ((pSrc[SrcX >> 3] & (0x80 >> (SrcX & 7))) ? 255 : 0) : pSrc[SrcX];
		}
	}

	rGlyph.m_pBitmap = rBitmap.GetPtr();
}
