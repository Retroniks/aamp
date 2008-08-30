// ----------------------------------------------------------------
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_PROPERTYLIST
#define FRAMEWORK_GUI_PROPERTYLIST

#include <framework/base/propertycontainer.h>
#include "guilistbox.h"
#include "guisystem.h"

namespace NFramework
{
	class CVariant;
	class CGuiSkin;
	class CGuiListBox;
	class CGuiRenderAdapter;

	//
	// Property List (Visualized property container)
	//
	class CGuiPropertyList : public CGuiElement
	{
		typedef TSharedPtr<CGuiListBox> CGuiListBoxSPtr;

		RTTI_SINGLE_INHERITANCE(CGuiPropertyList, CGuiElement);

	public:
		void						Initialize(const CGuiSkin *);
		void						SetProperties(const CPropertyContainer &);
		void						SetTemplateContainer(const CStringPropertyContainer &);
		void						SetSize(const ivec2 &Size);

		CGuiSkin::CImage&			GetCellImage()					{ return m_CellImage; }
		CGuiListBoxSPtr&			GetListBox()					{ return m_ListBox; }
		const CPropertyContainer&	GetPropertyContainer()	const	{ return m_PropertyContainer; }

	private:
		CGuiListItemSPtr			CreateVariantItem(const CString &Key, CVariant *);
		ivec2						GetItemPosition(int Index);
		ivec2						GetItemScreenPosition(int Index);

	private:
		CGuiListBoxSPtr				m_ListBox;
		CPropertyContainer			m_PropertyContainer;
		CGuiSkin::CImage			m_CellImage;
	};
}

#endif
