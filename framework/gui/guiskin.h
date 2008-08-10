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
	class CGuiRenderAdapter;

	// Skin
	class CGuiSkin
	{
	public:
		class CImage
		{
		public:
			CImage();
			CImage(const ivec4 &Rect);
			CImage(const ivec4 &Rect, const ivec2 &BorderSize);

			void					Draw(CGuiRenderAdapter *, int x, int y) const;
			void					Draw(CGuiRenderAdapter *, const ivec2 &Position) const;
			void					DrawTiled(CGuiRenderAdapter *, const ivec2 &Position, const ivec2 &Size) const;
			void					DrawTiledH(CGuiRenderAdapter *, int x, int y, int Width) const;
			void					DrawTiledV(CGuiRenderAdapter *, int x, int u, int Height) const;
			void					DrawTiledH(CGuiRenderAdapter *, const ivec2 &Position, int Width) const;
			void					DrawTiledV(CGuiRenderAdapter *, const ivec2 &Position, int Height) const;

			int						GetWidth()		const	{ return u1-u0; }
			int						GetHeight()		const	{ return v1-v0; }
			ivec2					GetSize()		const	{ return ivec2(u1-u0, v1-v0); }

		private:
			bool					m_Valid;
			ivec2					m_BorderSize;

			int						u0, v0, u1, v1;
		};

		CGuiSkin();
		~CGuiSkin();

		bool						Load(CInputStream &);

		bool						IsLoaded()									const	{ return m_Loaded; }
		const CTextureSPtr&			GetTexture()								const	{ return m_Texture; }
		const CBitmapFont&			GetFont()									const	{ return m_Font; }
		const CPropertyContainer&	GetElementContainer(const char *pName)		const	{ return m_Container.GetContainer(pName); }

	protected:
		bool						m_Loaded;
		CBitmapFont					m_Font;
		CTextureSPtr				m_Texture;
		CPropertyContainer			m_Container;
	};
}

#endif
