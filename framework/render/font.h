// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/adt/string.h>
#include <framework/base/io/stream.h>
#include "renderdrv.h"
#include "image.h"

class FAtlasPacker;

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
	virtual void PrepareRender() { }

	virtual bool CacheString(const FString&, int Size) { return true; }
	virtual bool RasterString(FImage& rDest, const FString&, int Size) { return false; }

	virtual int GetHeight(int Size) const pure;
	virtual FTextureSP GetTexture() const pure;

	virtual int GetKerning(uint32 iGlyphLeft, uint32 iGlyph) { return 0; }
	virtual bool GetGlyphInfo(uint8 iGlyph, int Size, FFontGlyphInfo& rInfo) pure;
	virtual bool GetFontMetrics(int Size, FFontMetrics& rMetrics) pure;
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

	virtual int GetHeight(int Size) const { return m_CharHeight; }
	virtual FTextureSP GetTexture() const { return m_Texture; }
	virtual bool GetGlyphInfo(uint8 iGlyph, int Size, FFontGlyphInfo& rInfo);
	virtual bool GetFontMetrics(int Size, FFontMetrics& rMetrics);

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FVectorFont
// Description: Vector font
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FVectorFont : public FFont
{
	enum
	{
		TTF_MAX_SIZE = 128,
	};

	struct LGlyph
	{
		LGlyph() : m_bUsed(false), m_bCached(false) { }

		int16 m_AdvanceX;

		int16 m_x0;
		int16 m_x1;
		int16 m_y0;
		int16 m_y1;

		int8 m_OffsetX;
		int8 m_OffsetY;

		bool m_bUsed;
		bool m_bCached;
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

public:
	FVectorFont();
	~FVectorFont();

	virtual bool Load(FInputStream&);
	virtual void PrepareRender();

	virtual bool CacheString(const FString&, int Size);
	virtual bool RasterString(FImage& rDest, const FString&, int Size);

	virtual int GetHeight(int Size) const { return Size; }
	virtual FTextureSP GetTexture() const { return m_CacheTexture; }
	
	virtual int GetKerning(uint32 iGlyphLeft, uint32 iGlyph);
	virtual bool GetGlyphInfo(uint8 iGlyph, int Size, FFontGlyphInfo& rInfo);
	virtual bool GetFontMetrics(int Size, FFontMetrics& rMetrics);

private:
	bool CacheGlyph(uint8 Glyph, int Size);
	bool RepackGlyphs(const FArray<uint8, true> &iGlyphs, int Size);

	const FImage& GetImage() const { return m_CacheImage; }

private:
	struct FVectorFontPrivateData* m_pPrivateData;

	bool m_bDirty;
	int16 m_iCacheSize;

	FImage m_CacheImage;
	FTextureSP m_CacheTexture;
	FMemoryWriter m_FontData;
	FScopePtr<FAtlasPacker> m_Packer;
	LGlyph* m_Glyphs[TTF_MAX_SIZE];
};
