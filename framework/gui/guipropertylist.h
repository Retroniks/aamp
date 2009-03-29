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

		// Events
		class CPropertyListChangeEvent : public CGuiEvent
		{
		public:
			CPropertyListChangeEvent(CElementSPtr Source, const CStringPropertyContainer *pContainer, const CString &Key)
				: CGuiEvent(Source), m_pContainer(pContainer), m_Key(Key) { }

			const CString& GetKey() const { return m_Key; }
			const CStringPropertyContainer& GetContainer() const { return *m_pContainer; }

		private:
			CString m_Key;
			const CStringPropertyContainer* m_pContainer;
		};

		//
		// A property list is like a visualized property container
		//
		class CPropertyList : public CElement
		{
			typedef TSharedPtr<CListView> CListViewSPtr;
			typedef CStringPropertyContainer CContainer;

			FW_RTC_DECLARE(CPropertyList, CElement);

		public:
			void				Initialize();
			void				SetProperties(const CPropertyContainer &);
			void				SetContainer(const CContainer &Template, const CContainer &Properties);
			void				SetSize(const ivec2 &Size);

			CSkin::CImage&		GetCellImage()					{ return m_CellImage; }
			CListViewSPtr&		GetListView()					{ return m_ListView; }
			const CContainer&	GetContainer()			const	{ return m_PropertyContainer; }

			// Signals
			TSignal1<CPropertyListChangeEvent> OnChangeSignal;

		private:
			CListViewItemSPtr	CreateVariantItem(const CString &Key, CVariant *, bool bReadOnly);
			ivec2				GetItemPosition(int Index);
			ivec2				GetItemAbsolutePosition(int Index);

		private:
			CListViewSPtr		m_ListView;
			CSkin::CImage		m_CellImage;
			CContainer			m_PropertyContainer;
		};
	}
}

#endif
