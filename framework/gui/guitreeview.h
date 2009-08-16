// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUI_TREEVIEW
#define FRAMEWORK_GUI_TREEVIEW

#include <framework/base/propertycontainer.h>
#include "guilistview.h"
#include "guisystem.h"
#include "guievent.h"

namespace NFramework
{
	class CCanvas;

	namespace NGui
	{
		class CSkin;
		class CScrollBar;
		class CTreeView;
		class CTreeViewItem;
		class CVerticalScrollBar;

		typedef TWeakPtr<CTreeView> CTreeViewWP;
		typedef TSharedPtr<CTreeView> CTreeViewSP;
		typedef TWeakPtr<CTreeViewItem> CTreeViewItemWP;
		typedef TSharedPtr<CTreeViewItem> CTreeViewItemSP;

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

			bool						TryDragAndDrop(CDragAndDropSP &);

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
			CSkinPart					m_SkinPart_Expand;
			CSkinPart					m_SkinPart_Contract;
			TWeakPtr<CTreeView> 		m_Owner;
			TArray<CTreeViewItemSP>		m_Items;
		};

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CTreeView
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CTreeView : public CElement
		{
			F_RTC_DECLARE(CTreeView, CElement);

			typedef TSharedPtr<CListView> CListViewSP;
			typedef TSignal1<CSelectEvent> CSignalSelect;
			typedef const TArray<CTreeViewItemWP> CTreeViewItemConstArray;

		public:
			CTreeView();
			~CTreeView();

			void						Initialize();
			void						SetProperties(const CPropertyContainer &);

			void						Clear();
			void						Select(const CTreeViewItemSP &);
			void						RebuildItemList();

			void						AddItem(const CTreeViewItemSP &Item, CTreeViewItemSP Parent = CTreeViewItemSP());
			void						RemoveItem(int Index);
			void						RemoveItem(const CTreeViewItemSP &Parent, int Index);

			void						SetSize(const ivec2 &Size);
			
			CTreeViewItemWP				GetSelectedItem();
			CTreeViewItemConstArray&	GetItemArray() const { return m_AllItems; }

			CSignalSelect				Signal_OnSelect;
			CSignalSelect				Signal_OnDeselect;

		private:
			void						RebuildItemList(const CTreeViewItemSP &, int Indentation);

		private:
			CListViewSP					m_ListView;
			TArray<CTreeViewItemSP>		m_RootItems;
			TArray<CTreeViewItemWP>		m_AllItems;
		};
	}
}

#endif
