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

	//
	// Skin
	//
	class CGuiSkin
	{
	public:
		class CImage
		{
		public:
			CImage();
			CImage(const vec4 &Rect);
			CImage(const vec4 &Rect, const vec2 &BorderSize);

			void					Draw(int x, int y) const;
			void					Draw(const ivec2 &Position) const;
			void					DrawTiled(const ivec2 &Position, const ivec2 &Size) const;
			void					DrawTiledH(int x, int y, int Width) const;
			void					DrawTiledV(int x, int u, int Height) const;
			void					DrawTiledH(const ivec2 &Position, int Width) const;
			void					DrawTiledV(const ivec2 &Position, int Height) const;

			int						GetWidth()		const	{ return u1-u0; }
			int						GetHeight()		const	{ return v1-v0; }

		private:
			bool					m_Valid;
			ivec2					m_BorderSize;

			int						u0, v0, u1, v1;
		};

		CGuiSkin();
		~CGuiSkin();

		bool						Load(CInputStream &);
		void						DrawMouseCursor(const ivec2 &);

		void						PerpareToDraw()								const	{ m_Skin->Bind(0); }
		void						PerpareToPrint()							const	{ m_Font.Bind(); }
		bool						IsLoaded()									const	{ return m_Loaded; }
		const CBitmapFont&			GetFont()									const	{ return m_Font; }
		const CPropertyContainer&	GetElementContainer(const char *pName)		const	{ return m_ComnponentsContainer.GetContainer(pName); }

	protected:
		bool						m_Loaded;
		CTextureSPtr				m_Skin;
		CBitmapFont					m_Font;

		CImage						m_MouseCursorImage;
		CPropertyContainer			m_ComnponentsContainer;
	};
}

#endif
