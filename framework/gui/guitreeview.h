// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_TREEVIEW
#define FRAMEWORK_GUI_TREEVIEW

#include <framework/base/propertycontainer.h>
#include "guidraganddrop.h"
#include "guilistview.h"
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	namespace NGui
	{
		class CSkin;
		class CScrollBar;
		class CTreeView;
		class CTreeViewItem;
		class CRenderAdapter;
		class CVerticalScrollBar;

		typedef TWeakPtr<CTreeView> CTreeViewWPtr;
		typedef TSharedPtr<CTreeView> CTreeViewSPtr;
		typedef TWeakPtr<CTreeViewItem> CTreeViewItemWPtr;
		typedef TSharedPtr<CTreeViewItem> CTreeViewItemSPtr;

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CTreeViewItem
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CTreeViewItem : public CListViewItem
		{
			F_RTC_DECLARE(CTreeViewItem, CListViewItem);

			friend class CTreeView;

		public:
			CTreeViewItem(const CString &Text, int IconIndex);

			void						Initialize();
			void						Draw();

			bool						OnMouseClick(const NInputKit::CMouseController &, int Button);
			bool						OnMouseDblClick(const NInputKit::CMouseController &, int Button);

			void						SetText(const CString &Text)				{ m_Text = Text; }
			void						SetOwner(const TWeakPtr<CTreeView> &Owner)	{ m_Owner = Owner; }
			void						SetUnfolded(bool bUnfolded)					{ m_bUnfolded = bUnfolded; }

			const CString&				GetText() const								{ return m_Text; }
			ivec2						GetIconOffset() const;
			ivec2						GetTextOffset() const;
			bool						IsUnfolded() const							{ return m_bUnfolded; }

		private:
			void						RebuildItemList();

		private:
			bool						m_bUnfolded;
			int							m_IconIndex;
			int							m_Indentation;

			CString						m_Text;
			CSkin::CImage				m_ExpandImage;
			CSkin::CImage				m_ContractImage;
			TWeakPtr<CTreeView> 		m_Owner;
			TArray<CTreeViewItemSPtr>	m_Items;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CTreeView
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CTreeView : public CElement
		{
			typedef TSharedPtr<CListView> CListViewSPtr;
			typedef const TArray<CTreeViewItemWPtr> CTreeViewItemConstArray;

			F_RTC_DECLARE(CTreeView, CElement);

		public:
			CTreeView();
			~CTreeView();

			void						Initialize();
			void						SetProperties(const CPropertyContainer &);

			void						Clear();
			void						RebuildItemList();

			void						AddItem(const CTreeViewItemSPtr &Item, CTreeViewItemSPtr Parent = CTreeViewItemSPtr());
			void						RemoveItem(int Index);
			void						RemoveItem(const CTreeViewItemSPtr &Parent, int Index);

			void						SetSize(const ivec2 &Size);
			
			CTreeViewItemWPtr			GetSelectedItem();
			CTreeViewItemConstArray&	GetItemArray() const { return m_AllItems; }

			TSignal1<CSelectEvent>		OnSelectSignal;

		private:
			void						RebuildItemList(const CTreeViewItemSPtr &, int Indentation);

		private:
			CListViewSPtr				m_ListView;
			TArray<CTreeViewItemSPtr>	m_RootItems;
			TArray<CTreeViewItemWPtr>	m_AllItems;
		};
	}
}

#endif
