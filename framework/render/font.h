// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FONT
#define FRAMEWORK_FONT

#include <framework/base/base.h>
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

		virtual bool Load(CInputStream &) pure;
		virtual void CacheString(const CString &) { }
		virtual int MeasureString(const CString &, fp32 Size) const pure;
//		virtual void Flush();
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

		void				Clear();
		bool				Load(CInputStream &);

		int					MeasureString(const CString &, fp32 Size = 0.0f) const;

		int					GetCharWidth()							const	{ return m_CharWidth; }
		int					GetCharHeight()							const	{ return m_CharHeight; }
		int					GetSpacing()							const	{ return m_Spacing;	}
		const ivec2&		GetOffset()								const	{ return m_Offset; }
		const CTextureSP&	GetTexture()							const	{ return m_Texture; }
		void				GetGlyphCoords(uint8, int &u, int &v)		const;

	private:
		bool				m_Ready;

		int					m_CharWidth;
		int					m_CharHeight;								 
		int					m_CharCountX;
		int					m_CharCountY;
		int					m_Spacing;
		ivec2				m_Offset;

		CTextureSP			m_Texture;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTrueTypeFont
	// Description: Vector font
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTrueTypeFont : public CFont
	{
		struct SGlyph
		{
			SGlyph() : m_bUsed(false), m_bCached(false) { }

			int16 m_x0;
			int16 m_x1;
			int16 m_y0;
			int16 m_y1;
			int32 m_Area;

			fp32 m_Size;
			fp32 m_AdvanceX;

			bool m_bUsed;
			bool m_bCached;
		};

		struct SSortContext
		{
			SSortContext(SGlyph *pGlyphs) : m_pGlyphs(pGlyphs) { }

			static bool Compare(const uint8 &iGlyph0, const uint8 &iGlyph1, void *pContext)
			{
				SSortContext *pSortContext = (SSortContext*)pContext;
				SGlyph *pGlyph0 = pSortContext->m_pGlyphs + iGlyph0;
				SGlyph *pGlyph1 = pSortContext->m_pGlyphs + iGlyph1;

				return pGlyph0->m_Area < pGlyph1->m_Area;
			}

			SGlyph* m_pGlyphs;
		};

	public:
		CTrueTypeFont();
		~CTrueTypeFont();
	
		bool Load(CInputStream &);
		bool CacheString(const CString &, fp32 Size);

		int MeasureString(const CString &, fp32 Size) const;

		const CImage& GetFontCache() const { return m_CacheImage; }

	private:
		bool CacheGlyph(uint8 Glyph, fp32 PixelSize);
		bool RepackGlyphs(const TArray<uint8, true> &iGlyphs);
	
	private:
		int m_iCacheSize;
		void* m_pFont;

		CImage m_CacheImage;
		CTextureSP m_CacheTexture;
		CMemoryWriter m_FontData;
		TScopePtr<CAtlasPacker> m_Packer;

		SGlyph m_Glyphs[256];
	};
}

#endif
