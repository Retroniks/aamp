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
		CSkin();
		~CSkin();

		bool					Load(CInputStream &);

		void					DrawComponent(const CSkinComponent *, int iSubComponent, int x, int y) const;
		void					DrawComponent(const CSkinComponent *, int iSubComponent, const ivec2 &Position) const;
		void					DrawTiledComponent(const CSkinComponent *, int iSubComponent, const ivec2 &Position, const ivec2 &Size) const;
		void					DrawTiledComponentH(const CSkinComponent *, int iSubComponent, int x, int y, int Width) const;
		void					DrawTiledComponentV(const CSkinComponent *, int iSubComponent, int x, int u, int Height) const;
		void					DrawTiledComponentH(const CSkinComponent *, int iSubComponent, const ivec2 &Position, int Width) const;
		void					DrawTiledComponentV(const CSkinComponent *, int iSubComponent, const ivec2 &Position, int Height) const;

		CSkinComponent*			GetComponent(const char *pName)			const;
		const CBitmapFont&		GetFont()								const	{ return m_Font; }
		bool					IsLoaded()								const	{ return m_Loaded; }
		void					PerpareToDraw()							const	{ m_Skin.Bind(); }
		void					PerpareToPrint()						const	{ m_Font.Bind(); }

		const CPropertyContainer& GetPropertyContainer()				const	{ return m_PropertyContainer; }

	protected:
		bool					ReadComponents(const class CSMLProperty &);

		bool					m_Loaded;
		CTexture				m_Skin;
		CBitmapFont				m_Font;

		CPropertyContainer		m_PropertyContainer;

		TVector<CSkinComponent*> m_Components;
	};
}

#endif

