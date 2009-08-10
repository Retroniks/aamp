// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUISKIN
#define FRAMEWORK_GUISKIN

#include <framework/base/propertycontainer.h>
#include <framework/math/vec2.h>
#include <framework/render/font.h>
#include <framework/render/color.h>
#include <framework/render/texture.h>

namespace NFramework
{
	class CCanvas;
	class CInputStream;

	namespace NGui
	{
		// Fonts
		enum EFont
		{
			FNT_DEFAULT,
			FNT_DEFAULT_BOLD,
			FNT_DEBUG,
			FNT_CUSTOM0,
			FNT_CUSTOM1,
			FNT_CUSTOM2,
			FNT_CUSTOM3,
			MAX_FONTS
		};

		// Color palette
		enum EColor
		{
			COLOR_SELECTED,
			COLOR_SELECTED_OUT_OF_FOCUS,
			MAX_COLORS,
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CSkinPart
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CSkinPart
		{
			friend class CSkin;

		public:
			CSkinPart();
			CSkinPart(const ivec4 &Rect, int iPaletteColor = 0);
			CSkinPart(const ivec4 &Rect, const ivec2 &BorderSize, int iPaletteColor = 0);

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
		// Class:		CSkin
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CSkin
		{
		public:
			CSkin();
			~CSkin();

			bool						Load(CInputStream &);

			void						Draw16x16Icon(CCanvas *, const ivec2 &Position, int iIcon) const;
			void						Draw32x32Icon(CCanvas *, const ivec2 &Position, int iIcon) const;

			void						Draw(CCanvas *, const CSkinPart &, int x, int y) const;
			void						Draw(CCanvas *, const CSkinPart &, const ivec2 &Position) const;
			void						DrawTiled(CCanvas *, const CSkinPart &, const ivec2 &Position, const ivec2 &Size) const;
			void						DrawTiledH(CCanvas *, const CSkinPart &, int x, int y, int Width) const;
			void						DrawTiledV(CCanvas *, const CSkinPart &, int x, int u, int Height) const;
			void						DrawTiledH(CCanvas *, const CSkinPart &, const ivec2 &Position, int Width) const;
			void						DrawTiledV(CCanvas *, const CSkinPart &, const ivec2 &Position, int Height) const;

			const CFont&				GetFont(EFont Font)							const;
			const CTextureSP&			GetBlackTexture()							const;
			const CTextureSP&			GetTexture()								const	{ return m_Texture; }
			const CPropertyContainer&	GetElementContainer(const char *pName)		const	{ return m_Container.GetContainer(pName); }
			const CColor&				GetPaletteColor(EColor Color)				const	{ return m_ColorPalette[Color]; }
			bool						IsLoaded()									const	{ return m_bLoaded; }

		protected:
			bool						m_bLoaded;

			CColor						m_ColorPalette[MAX_COLORS];

			TPodArray<CColor>			m_Palette;

			CFont						m_Fonts[MAX_FONTS];
			CTextureSP					m_Icons16;
			CTextureSP					m_Icons32;
			CTextureSP					m_Texture;
			CTextureSP					m_BlackTexture;
			CPropertyContainer			m_Container;
		};
	}
}

#endif
