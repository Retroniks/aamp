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

	namespace NGui
	{
		class CSkin;
		class CListView;
		class CRenderAdapter;

		//
		// A property list is like a visualized property container
		//
		class CPropertyList : public CElement
		{
			typedef TSharedPtr<CListView> CListViewSPtr;

			FW_RTTI_SINGLE_INHERITANCE(CPropertyList, CElement);

		public:
			void						Initialize();
			void						SetProperties(const CPropertyContainer &);
			void						SetTemplateContainer(const CStringPropertyContainer &);
			void						SetSize(const ivec2 &Size);

			CSkin::CImage&				GetCellImage()					{ return m_CellImage; }
			CListViewSPtr&				GetListView()					{ return m_ListView; }
			const CPropertyContainer&	GetPropertyContainer()	const	{ return m_PropertyContainer; }

		private:
			CListViewItemSPtr			CreateVariantItem(const CString &Key, CVariant *);
			ivec2						GetItemPosition(int Index);
			ivec2						GetItemAbsolutePosition(int Index);

		private:
			CListViewSPtr				m_ListView;
			CPropertyContainer			m_PropertyContainer;
			CSkin::CImage				m_CellImage;
		};
	}
}

#endif
