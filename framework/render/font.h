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

namespace NFramework
{
	class CAtlasPacker;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFont
	// Description: Font base class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CFont
	{
	public:
		virtual ~CFont() { }

		virtual bool 			Load(CInputStream &) pure;
		virtual void			PrepareRender() { }

		virtual bool			RasterString(CImage &rDest, const CString &, int Size) { return false; }

		virtual bool 			CacheString(const CString &, int Size = 16) { return true; }
		virtual int				MeasureString(const CString &, int Size = 16) pure;

		virtual ivec2			GetOffset() const { return ivec2(0, 0); }
		virtual int				GetHeight(int Size = 16) const pure;
		virtual CTextureSP		GetTexture() const pure;
		virtual bool			GetGlyphCoords(uint8 Glyph, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset, int Size = 16) pure;
		virtual bool			GetGlyphMetrics(uint8 Glyph, int &rAdvance, int Size = 16) pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFontContainer
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CFontContainer
	{
	public:
		CFontContainer();
		~CFontContainer();

		void					Add(const CString &Filename);
		void					Add(CInputStream &rStream);
		CFont*					Get(int iFont) { return m_Fonts[iFont]; }

	private:
		TArray<CFont*>			m_Fonts;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBitmapFont
	// Description: Bitmap font
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBitmapFont : public CFont
	{
	public:
		CBitmapFont();
		~CBitmapFont();

		void					Clear();
		bool					Load(CInputStream &);

		int						MeasureString(const CString &, int Size);

		ivec2					GetOffset() const { return m_Offset; }
		CTextureSP				GetTexture() const { return m_Texture; }
		int						GetHeight(int Size) const { return m_CharHeight; }

		bool					GetGlyphCoords(uint8 Glyph, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset, int Size);
		bool					GetGlyphMetrics(uint8 Glyph, int &rAdvance, int Size);

	private:
		bool					m_Ready;

		int						m_CharWidth;
		int						m_CharHeight;								 
		int						m_CharCountX;
		int						m_CharCountY;
		int						m_Spacing;
		ivec2					m_Offset;

		CTextureSP				m_Texture;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTrueTypeFont
	// Description: Vector font
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTrueTypeFont : public CFont
	{
		enum
		{
			TTF_MAX_SIZE = 128,
		};

		struct SGlyph
		{
			SGlyph() : m_bUsed(false), m_bCached(false) { }

			int8				m_OffsetX;
			int8				m_OffsetY;

			uint8 				m_Size;
			fp32 				m_AdvanceX;

			int16 				m_x0;
			int16 				m_x1;
			int16 				m_y0;
			int16 				m_y1;

			bool 				m_bUsed;
			bool 				m_bCached;
		};

		struct SSortContext
		{
			SSortContext(SGlyph *pGlyphs) : m_pGlyphs(pGlyphs) { }

			static bool Compare(const uint8 &iGlyph0, const uint8 &iGlyph1, void *pContext)
			{
				SSortContext *pSortContext = (SSortContext*)pContext;
				SGlyph *pGlyph0 = pSortContext->m_pGlyphs + iGlyph0;
				SGlyph *pGlyph1 = pSortContext->m_pGlyphs + iGlyph1;

				int32 Area0 = (pGlyph0->m_x1 - pGlyph0->m_x0) * (pGlyph0->m_y1 - pGlyph0->m_y0);
				int32 Area1 = (pGlyph1->m_x1 - pGlyph1->m_x0) * (pGlyph1->m_y1 - pGlyph1->m_y0);

				return Area0 < Area1;
			}

			SGlyph* m_pGlyphs;
		};

	public:
		CTrueTypeFont();
		~CTrueTypeFont();
	
		bool					Load(CInputStream &);
		void					PrepareRender();

		bool					RasterString(CImage &rDest, const CString &, int Size);

		bool					CacheString(const CString &, int Size);
		int						MeasureString(const CString &, int Size);

		int						GetHeight(int Size) const { return Size; }
		const CImage&			GetImage() const { return m_CacheImage; }
		CTextureSP				GetTexture() const { return m_CacheTexture; }
		bool					GetGlyphCoords(uint8 Glyph, ivec2 &rMinUV, ivec2 &rMaxUV, ivec2 &rOffset, int Size);
		bool					GetGlyphMetrics(uint8 Glyph, int &rAdvance, int Size);

	private:
		bool 					CacheGlyph(uint8 Glyph, int Size);
		bool 					RepackGlyphs(const TArray<uint8, true> &iGlyphs);

	private:
		bool					m_bDirty;
		void*					m_pFont;
		int						m_iCacheSize;

		CImage					m_CacheImage;
		CTextureSP				m_CacheTexture;
		CMemoryWriter			m_FontData;
		TScopePtr<CAtlasPacker> m_Packer;
		SGlyph*					m_Glyphs[TTF_MAX_SIZE];
	};
}

#endif
