// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FONT
#define FRAMEWORK_FONT

#include <framework/base/array.h>
#include <framework/base/string.h>
#include <framework/base/stream.h>
#include "texture.h"
#include "image.h"

class FAtlasPacker;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFont
// Description: Font base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFont
{
public:
	virtual ~FFont() { }

	virtual bool 			Load(FInputStream &) pure;
	virtual void			PrepareRender() { }

	virtual bool 			CacheString(const FString &, int Size) { return true; }
	virtual bool			RasterString(FImage &rDest, const FString &, int Size) { return false; }

	virtual ivec2			GetOffset() const { return ivec2(0, 0); }
	virtual int				GetHeight(int Size = 16) const pure;
	virtual CTextureSP		GetTexture() const pure;
	virtual bool			GetGlyphCoords(uint8 Glyph, int Size, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset) pure;
	virtual bool			GetGlyphMetrics(uint8 Glyph, int Size, int &rAdvance) pure;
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

	void					Add(const FString &Filename);
	void					Add(FInputStream &rStream);
	FFont*					Get(int iFont) { return m_Fonts[iFont]; }

private:
	FArray<FFont*>			m_Fonts;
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

	void					Clear();
	bool					Load(FInputStream &);

	ivec2					GetOffset() const { return m_Offset; }
	CTextureSP				GetTexture() const { return m_Texture; }
	int						GetHeight(int Size) const { return m_CharHeight; }

	bool					GetGlyphCoords(uint8 Glyph, int Size, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset);
	bool					GetGlyphMetrics(uint8 Glyph, int Size, int &rAdvance);

private:
	bool					m_bReady;

	int						m_CharWidth;
	int						m_CharHeight;								 
	int						m_CharCountX;
	int						m_CharCountY;
	int						m_Spacing;
	ivec2					m_Offset;

	CTextureSP				m_Texture;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTrueTypeFont
// Description: Vector font
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTrueTypeFont : public FFont
{
	enum
	{
		TTF_MAX_SIZE = 128,
	};

	struct LGlyph
	{
		LGlyph() : m_bUsed(false), m_bCached(false) { }

		int8				m_OffsetX;
		int8				m_OffsetY;

		fp32 				m_AdvanceX;

		int16 				m_x0;
		int16 				m_x1;
		int16 				m_y0;
		int16 				m_y1;

		bool 				m_bUsed;
		bool 				m_bCached;
	};

	struct LSortContext
	{
		LSortContext(LGlyph *pGlyphs) : m_pGlyphs(pGlyphs) { }

		static bool Compare(const uint8 &iGlyph0, const uint8 &iGlyph1, void *pContext)
		{
			LSortContext *pSortContext = (LSortContext*)pContext;
			LGlyph *pGlyph0 = pSortContext->m_pGlyphs + iGlyph0;
			LGlyph *pGlyph1 = pSortContext->m_pGlyphs + iGlyph1;

			int32 Area0 = (pGlyph0->m_x1 - pGlyph0->m_x0) * (pGlyph0->m_y1 - pGlyph0->m_y0);
			int32 Area1 = (pGlyph1->m_x1 - pGlyph1->m_x0) * (pGlyph1->m_y1 - pGlyph1->m_y0);

			return Area0 < Area1;
		}

		LGlyph* m_pGlyphs;
	};

public:
	FTrueTypeFont();
	~FTrueTypeFont();

	bool					Load(FInputStream &);
	void					PrepareRender();

	bool					CacheString(const FString &, int Size);
	bool					RasterString(FImage &rDest, const FString &, int Size);

	int						GetHeight(int Size) const { return Size; }
	const FImage&			GetImage() const { return m_CacheImage; }
	CTextureSP				GetTexture() const { return m_CacheTexture; }
	bool					GetGlyphCoords(uint8 Glyph, int Size, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset);
	bool					GetGlyphMetrics(uint8 Glyph, int Size, int &rAdvance);

private:
	bool 					CacheGlyph(uint8 Glyph, int Size);
	bool 					RepackGlyphs(const FArray<uint8, true> &iGlyphs, int Size);

private:
	bool					m_bDirty;
	void*					m_pFont;
	int						m_iCacheSize;

	FImage					m_CacheImage;
	CTextureSP				m_CacheTexture;
	FMemoryWriter			m_FontData;
	FScopePtr<FAtlasPacker> m_Packer;
	LGlyph*					m_Glyphs[TTF_MAX_SIZE];
};

#endif
