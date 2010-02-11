// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_SKIN
#define FRAMEWORK_GTK_SKIN

#include <framework/base/registry.h>
#include <framework/math/vec2.h>
#include <framework/render/font.h>
#include <framework/render/color.h>
#include <framework/render/texture.h>

namespace NFramework
{
	class CCanvas;
	class CInputStream;

	// Fonts
	enum EGTK_Font
	{
		GTK_FNT_DEFAULT,
		GTK_FNT_DEFAULT_BOLD,
		GTK_FNT_CUSTOM0,
		GTK_FNT_CUSTOM1,
		GTK_FNT_CUSTOM2,
		GTK_FNT_CUSTOM3,
		GTK_MAX_FONTS
	};

	// Color palette
	enum EGTK_Color
	{
		GTK_COLOR_SELECTED,
		GTK_COLOR_SELECTED_OUT_OF_FOCUS,
		MAX_COLORS,
	};

	enum
	{
		GTK_FONTSIZE = 16, // TODO: Should live in CGTK_Skin as a variable
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_SkinPart
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_SkinPart
	{
		friend class CGTK_Skin;

	public:
		CGTK_SkinPart();
		CGTK_SkinPart(const ivec4 &Rect, int iPaletteColor = 0);
		CGTK_SkinPart(const ivec4 &Rect, const ivec2 &BorderSize, int iPaletteColor = 0);

		int						GetWidth()		const	{ return u1-u0; }
		int						GetHeight()		const	{ return v1-v0; }
		ivec2					GetSize()		const	{ return ivec2(u1-u0, v1-v0); }
		const ivec2&			GetBorderSize()	const	{ return m_BorderSize; }

	private:
		ivec2					m_BorderSize;
		int16					m_iPaletteColor;
		int16					u0, v0, u1, v1;
		bool					m_bValid;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGTK_Skin
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGTK_Skin
	{
	public:
		CGTK_Skin();
		~CGTK_Skin();

		bool						Load(CInputStream &);

		void						Draw16x16Icon(CCanvas *, const ivec2 &Position, int iIcon) const;
		void						Draw32x32Icon(CCanvas *, const ivec2 &Position, int iIcon) const;

		void						Draw(CCanvas *, const CGTK_SkinPart &, int x, int y) const;
		void						Draw(CCanvas *, const CGTK_SkinPart &, const ivec2 &Position) const;
		void						DrawTiled(CCanvas *, const CGTK_SkinPart &, const ivec2 &Position, const ivec2 &Size) const;
		void						DrawTiledH(CCanvas *, const CGTK_SkinPart &, int x, int y, int Width) const;
		void						DrawTiledV(CCanvas *, const CGTK_SkinPart &, int x, int u, int Height) const;
		void						DrawTiledH(CCanvas *, const CGTK_SkinPart &, const ivec2 &Position, int Width) const;
		void						DrawTiledV(CCanvas *, const CGTK_SkinPart &, const ivec2 &Position, int Height) const;

		CFont*						GetFont(EGTK_Font Font);
		const CTextureSP&			GetTexture()								const	{ return m_Texture; }
		const CRegistry&			GetElementContainer(const char *pName)		const	{ return m_Container.GetContainer(pName); }
		const CColor&				GetPaletteColor(EGTK_Color Color)				const	{ return m_ColorPalette[Color]; }
		bool						IsLoaded()									const	{ return m_bLoaded; }

	protected:
		bool						m_bLoaded;

		CColor						m_ColorPalette[MAX_COLORS];

		TArrayPOD<CColor>			m_Palette;

		CTextureSP					m_Icons16;
		CTextureSP					m_Icons32;
		CTextureSP					m_Texture;
		CRegistry					m_Container;
		CFontContainer				m_FontContainer;
	};
}

#endif
