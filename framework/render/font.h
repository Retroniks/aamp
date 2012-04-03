// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/map.h>
#include <framework/base/adt/array.h>
#include "renderdrv.h"
#include "image.h"

class FString;
class FAtlasPacker;
class FInputStream;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFontMetrics
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FFontMetrics
{
	int16 m_Height;
	int16 m_Ascender;
	int16 m_Descender;
	int16 m_VisualAscender;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFontGlyphInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FFontGlyphInfo
{
	ivec2 m_MinUV;
	ivec2 m_MaxUV;
	ivec2 m_Offset;
	int16 m_AdvanceX;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFont
// Description: Font base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFont
{
public:
	virtual ~FFont() { }

	virtual bool Load(FInputStream&) pure;
	virtual void BuildTexture() { }

	virtual bool CacheString(const FString&, int Size) { return true; }
	virtual bool RasterString(FImage& rDest, const FString&, int Size) { return false; }

	virtual int GetHeight(int Size) const pure; // REMOVE
	virtual FTextureSP GetTexture() const pure;

	virtual int GetKerning(uint32 iGlyphLeft, uint32 iGlyph) { return 0; }
	virtual bool GetFontMetrics(int Size, FFontMetrics& rMetrics) pure;
	virtual bool GetGlyphInfo(uint32 CharacterCode, int Size, FFontGlyphInfo& rInfo) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFontContainer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFontContainer
{
public:
	FFontContainer();
	~FFontContainer();

	void Clear();
	void Add(const FString& Filename);
	void Add(FInputStream& rStream);
	FFont* Get(int iFont) { return m_Fonts[iFont]; }

private:
	FArray<FFont*> m_Fonts;
};
/*
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBitmapFont
// Description: Bitmap font
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBitmapFont : public FFont
{
public:
	FBitmapFont();
	~FBitmapFont();

	void Clear();
	virtual bool Load(FInputStream&);

	virtual FTextureSP GetTexture() const { return m_Texture; }
	virtual int GetHeight(int Size) const { return m_CharHeight; } // REMOVE
	virtual bool GetFontMetrics(int Size, FFontMetrics& rMetrics);
	virtual bool GetGlyphInfo(uint8 iGlyph, int Size, FFontGlyphInfo& rInfo);

private:
	bool m_bReady;

	int m_CharWidth;
	int m_CharHeight;
	int m_CharCountX;
	int m_CharCountY;
	int m_Spacing;
	ivec2 m_Offset;

	FTextureSP m_Texture;
};
*/

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFreeTypeFont
// Description: Vector font
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFreeTypeFont : public FFont
{
	enum
	{
		TTF_MAX_SIZE = 128,
	};

	struct LGlyph
	{
		LGlyph() : m_FrameTouched(0) { }

		uint32 m_FrameTouched;

		int16 m_AdvanceX;
		int16 m_x0;
		int16 m_x1;
		int16 m_y0;
		int16 m_y1;

		int8 m_OffsetX;
		int8 m_OffsetY;
	};

	struct LSortContext
	{
		LSortContext(LGlyph* pGlyphs) : m_pGlyphs(pGlyphs) { }

		static bool Compare(const uint8& iGlyph0, const uint8& iGlyph1, void* pContext)
		{
			LSortContext* pSortContext = (LSortContext*)pContext;
			LGlyph* pGlyph0 = pSortContext->m_pGlyphs + iGlyph0;
			LGlyph* pGlyph1 = pSortContext->m_pGlyphs + iGlyph1;

			int32 Area0 = (pGlyph0->m_x1 - pGlyph0->m_x0) * (pGlyph0->m_y1 - pGlyph0->m_y0);
			int32 Area1 = (pGlyph1->m_x1 - pGlyph1->m_x0) * (pGlyph1->m_y1 - pGlyph1->m_y0);

			return Area0 < Area1;
		}

		LGlyph* m_pGlyphs;
	};

	typedef FMap<uint64, LGlyph> LGlyphMap;

public:
	FFreeTypeFont();
	~FFreeTypeFont();

	virtual bool Load(FInputStream&);
	virtual void BuildTexture();

	virtual bool CacheString(const FString&, int Size);
	virtual bool RasterString(FImage& rDest, const FString&, int Size);

	virtual int GetHeight(int Size) const { return Size; } // REMOVE
	virtual FTextureSP GetTexture() const { return m_CacheTexture; }

	virtual int GetKerning(uint32 iGlyphLeft, uint32 iGlyph);
	virtual bool GetFontMetrics(int Size, FFontMetrics& rMetrics);
	virtual bool GetGlyphInfo(uint32 CharacterCode, int Size, FFontGlyphInfo& rInfo);

private:
	bool CacheGlyph(uint32 iGlyph, int Size);
	bool RepackGlyphs(const FArray<uint8, true> &iGlyphs, int Size);
	uint64 GetGlyphKey(uint32 iGlyph, int Size);
	uint32 GetGlyphIndex(uint32 CharacterCode);

private:
	struct FVectorFontPrivateData* m_pPrivateData;

	bool m_bDirty;

	uint32 m_Frame;
	uint16 m_iCacheSize;

	FImage m_CacheImage;
	FTextureSP m_CacheTexture;
	FMemoryWriter m_FontData;
	FScopePtr<FAtlasPacker> m_Packer;
	LGlyphMap m_GlyphMap;
};
