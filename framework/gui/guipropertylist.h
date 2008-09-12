// ----------------------------------------------------------------
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_PROPERTYLIST
#define FRAMEWORK_GUI_PROPERTYLIST

#include <framework/base/propertycontainer.h>
#include "guilistview.h"
#include "guisystem.h"

namespace NFramework
{
	class CVariant;
	class CGuiSkin;
	class CGuiListView;
	class CGuiRenderAdapter;

	//
	// A property list is like a visualized property container
	//
	class CGuiPropertyList : public CGuiElement
	{
		typedef TSharedPtr<CGuiListView> CGuiListViewSPtr;

		RTTI_SINGLE_INHERITANCE(CGuiPropertyList, CGuiElement);

	public:
		void						Initialize();
		void						SetProperties(const CPropertyContainer &);
		void						SetTemplateContainer(const CStringPropertyContainer &);
		void						SetSize(const ivec2 &Size);

		CGuiSkin::CImage&			GetCellImage()					{ return m_CellImage; }
		CGuiListViewSPtr&			GetListView()					{ return m_ListView; }
		const CPropertyContainer&	GetPropertyContainer()	const	{ return m_PropertyContainer; }

	private:
		CGuiListViewItemSPtr			CreateVariantItem(const CString &Key, CVariant *);
		ivec2						GetItemPosition(int Index);
		ivec2						GetItemAbsolutePosition(int Index);

	private:
		CGuiListViewSPtr			m_ListView;
		CPropertyContainer			m_PropertyContainer;
		CGuiSkin::CImage			m_CellImage;
	};
}

#endif
