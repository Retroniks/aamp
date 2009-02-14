// ----------------------------------------------------------------
// File: guiskin.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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
			FNT_DEFUALT,
			FNT_DEFAULT_BOLD,
			FNT_CUSTOM0,
			FNT_CUSTOM1,
			FNT_CUSTOM2,
			FNT_CUSTOM3,
		};

		// Skin
		class CSkin
		{
			struct SFont
			{
				int32 m_Id;
				TSharedPtr<CBitmapFont> m_Font;
			};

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

			private:
				bool					m_Valid;
				ivec2					m_BorderSize;

				int						u0, v0, u1, v1;
			};

			CSkin();
			~CSkin();

			bool						Load(CInputStream &);

			void						Draw16x16Icon(CRenderAdapter *, const ivec2 &Position, int Index) const;
			void						Draw32x32Icon(CRenderAdapter *, const ivec2 &Position, int Index) const;

			const CBitmapFont&			GetFont(const char *pId)					const;
			const CTextureSPtr&			GetBlackTexture()							const;
			const CTextureSPtr&			GetTexture()								const	{ return m_Texture; }
			const CPropertyContainer&	GetElementContainer(const char *pName)		const	{ return m_Container.GetContainer(pName); }
			const ivec4&				GetSelectionColor()							const	{ return m_SelectionColor; }
			bool						IsLoaded()									const	{ return m_Loaded; }

		protected:
			bool						m_Loaded;

			ivec4						m_SelectionColor;

			TArray<SFont>				m_Fonts;
			CTextureSPtr				m_Icons;
			CTextureSPtr				m_Texture;
			CTextureSPtr				m_BlackTexture;
			CPropertyContainer			m_Container;
		};
	}
}

#endif
