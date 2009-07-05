// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guipropertylist.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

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

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CPropertyListChangeEvent
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CPropertyListChangeEvent : public CGuiEvent
		{
		public:
			CPropertyListChangeEvent(CElementSP Source, const CStringPropertyContainer *pContainer, const CString &Key)
				: CGuiEvent(Source), m_pContainer(pContainer), m_Key(Key) { }

			const CString& GetKey() const { return m_Key; }
			const CStringPropertyContainer& GetContainer() const { return *m_pContainer; }

		private:
			CString m_Key;
			const CStringPropertyContainer* m_pContainer;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CPropertyList
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CPropertyList : public CElement
		{
			F_RTC_DECLARE(CPropertyList, CElement);

			typedef TSharedPtr<CListView> CListViewSP;
			typedef CStringPropertyContainer CContainer;
			typedef TSignal1<CPropertyListChangeEvent> CSignalChange;

		public:
			void				Initialize();
			void				SetProperties(const CPropertyContainer &);
			void				SetContainer(const CContainer &Template, const CContainer &Properties);
			void				SetSize(const ivec2 &Size);

			CSkin::CImage&		GetCellImage()					{ return m_CellImage; }
			CListViewSP&		GetListView()					{ return m_ListView; }
			const CContainer&	GetContainer()			const	{ return m_PropertyContainer; }

			CSignalChange		Signal_OnChange;

		private:
			CListViewItemSP		CreateVariantItem(const CString &Key, CVariant *, const CString &TemplateValue, bool bReadOnly);
			ivec2				GetItemPosition(int Index);
			ivec2				GetItemAbsolutePosition(int Index);

		private:
			CListViewSP			m_ListView;
			CSkin::CImage		m_CellImage;
			CContainer			m_PropertyContainer;
		};
	}
}

#endif
