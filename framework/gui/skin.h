// ----------------------------------------------------------------
// File: skin.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_SKIN
#define FRAMEWORK_GUI_SKIN

#include <framework/base/propertycontainer.h>
#include <framework/math/vector2.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/bitmapfont.h>

namespace NFramework
{
	class CInputStream;

	//
	// Skin Component
	//
	class CSkinComponent
	{
		friend class CSkin;

	public:
		// Sub-Component
		class CComponent
		{
		public:
			int					GetWidth()													const	{ return u1 - u0; }
			int					GetHeight()													const	{ return v1 - v0; }

			int					u0,v0, u1,v1;
		};

		CSkinComponent()																			{ m_TileHOffset = m_TileVOffset = 0; }

		int						GetWidth(int iSubComp=0)									const	{ return m_SubComponents[iSubComp].GetWidth(); }
		int						GetHeight(int iSubComp=0)									const	{ return m_SubComponents[iSubComp].GetHeight(); }
		int						GetNumParams()												const	{ return m_Params.GetLength(); }
		int16					GetParam(int i)												const	{ return m_Params[i]; }
		const CString&			GetName()													const	{ return m_Name; }
		const CComponent&		GetSubComponent(int i)										const	{ return m_SubComponents[i]; }

	private:
		CString					m_Name;

		uint8					m_TileHOffset;
		uint8					m_TileVOffset;

		TVector<CComponent>		m_SubComponents;
		TVector<int16>			m_Params;
	};

	//
	// Skin
	//
	class CSkin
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

		CSkin();
		~CSkin();

		bool						Load(CInputStream &);
		void						DrawMouseCursor(const ivec2 &);

		void						PerpareToDraw()								const	{ m_Skin.Bind(); }
		void						PerpareToPrint()							const	{ m_Font.Bind(); }
		bool						IsLoaded()									const	{ return m_Loaded; }
		const CBitmapFont&			GetFont()									const	{ return m_Font; }
		CSkinComponent*				GetComponent(const char *pName)				const;
		const CPropertyContainer&	GetComponentContainer(const char *pName)	const	{ return m_ComnponentsContainer.GetContainer(pName); }

	protected:
		bool						m_Loaded;
		CTexture					m_Skin;
		CBitmapFont					m_Font;

		CImage						m_MouseCursorImage;
		CPropertyContainer			m_ComnponentsContainer;
		TVector<CSkinComponent*>	m_Components;
	};
}

#endif

