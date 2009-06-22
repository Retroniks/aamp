// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUISKIN
#define FRAMEWORK_GUISKIN

#include <framework/base/propertycontainer.h>
#include <framework/math/vec2.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/bitmapfont.h>

namespace NFramework
{
	class CInputStream;

	namespace NGui
	{
		class CRenderAdapter;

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

		// Skin
		class CSkin
		{
		public:
			class CImage
			{
			public:
				CImage();
				CImage(const ivec4 &Rect);
				CImage(const ivec4 &Rect, const ivec2 &BorderSize);

				void					Draw(CRenderAdapter *, int x, int y) const;
				void					Draw(CRenderAdapter *, const ivec2 &Position) const;
				void					DrawTiled(CRenderAdapter *, const ivec2 &Position, const ivec2 &Size) const;
				void					DrawTiledH(CRenderAdapter *, int x, int y, int Width) const;
				void					DrawTiledV(CRenderAdapter *, int x, int u, int Height) const;
				void					DrawTiledH(CRenderAdapter *, const ivec2 &Position, int Width) const;
				void					DrawTiledV(CRenderAdapter *, const ivec2 &Position, int Height) const;

				int						GetWidth()		const	{ return u1-u0; }
				int						GetHeight()		const	{ return v1-v0; }
				ivec2					GetSize()		const	{ return ivec2(u1-u0, v1-v0); }
				const ivec2&			GetBorderSize()	const	{ return m_BorderSize; }

			private:
				bool					m_bValid;
				ivec2					m_BorderSize;

				int16					u0, v0, u1, v1;
			};

			CSkin();
			~CSkin();

			bool						Load(CInputStream &);

			void						Draw16x16Icon(CRenderAdapter *, const ivec2 &Position, int Index) const;
			void						Draw32x32Icon(CRenderAdapter *, const ivec2 &Position, int Index) const;

			const CBitmapFont&			GetFont(EFont Font)							const;
			const CTextureSP&			GetBlackTexture()							const;
			const CTextureSP&			GetTexture()								const	{ return m_Texture; }
			const CPropertyContainer&	GetElementContainer(const char *pName)		const	{ return m_Container.GetContainer(pName); }
			const ivec4&				GetPaletteColor(EColor Color)				const	{ return m_ColorPalette[Color]; }
			bool						IsLoaded()									const	{ return m_bLoaded; }

		protected:
			bool						m_bLoaded;

			ivec4						m_ColorPalette[MAX_COLORS];

			CBitmapFont					m_Fonts[MAX_FONTS];
			CTextureSP					m_Icons16;
			CTextureSP					m_Icons32;
			CTextureSP					m_Texture;
			CTextureSP					m_BlackTexture;
			CPropertyContainer			m_Container;
		};
	}
}

#endif
