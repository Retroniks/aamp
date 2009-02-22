// ----------------------------------------------------------------
// File: guitreeview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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

		typedef TWeakPtr<CTreeViewItem> CTreeViewItemWPtr;
		typedef TSharedPtr<CTreeViewItem> CTreeViewItemSPtr;

		// Tree view item
		class CTreeViewItem : public CListViewItem
		{
			FW_RTTI_SINGLE_INHERITANCE(CTreeViewItem, CListViewItem);

			friend class CTreeView;

		public:
			CTreeViewItem(const CString &Text, int IconIndex);

			void				Initialize();
			void				Draw();

			bool				OnMouseDown(const NInputKit::CMouseController &, int Button);
			void				SetOwner(const TWeakPtr<CTreeView> &Owner) { m_Owner = Owner; }

			bool				IsUnfolded()	const	{ return m_bUnfolded; }
			const CString&		GetText()		const	{ return m_Text; }
			ivec2				GetIconOffset()	const;
			ivec2				GetTextOffset()	const;

		private:
			void				RebuildItemList();

		private:
			bool				m_bUnfolded;

			int					m_IconIndex;
			int					m_Indentation;

			CString				m_Text;
			CSkin::CImage		m_ExpandImage;
			CSkin::CImage		m_ContractImage;
			TWeakPtr<CTreeView> m_Owner;
			TArray<CTreeViewItemSPtr> m_Items;
		};

		// Tree View
		class CTreeView : public CElement
		{
			typedef TSharedPtr<CListView> CListViewSPtr;

			FW_RTTI_SINGLE_INHERITANCE(CTreeView, CElement);

		public:
			CTreeView();
			~CTreeView();

			void				Initialize();
			void				SetProperties(const CPropertyContainer &);

			void				Clear();
			void				RebuildItemList();

			void				AddItem(const CTreeViewItemSPtr &Item);
			void				AddItem(const CTreeViewItemSPtr &Parent, const CTreeViewItemSPtr &Item);
			void				RemoveItem(int Index);
			void				RemoveItem(const CTreeViewItemSPtr &Parent, int Index);

			void				SetSize(const ivec2 &Size);
			CTreeViewItemWPtr	GetSelectedItem();

		private:
			void				RebuildItemList(const CTreeViewItemSPtr &, int Indentation);

		private:
			CListViewSPtr		m_ListView;
			TArray<CTreeViewItemSPtr> m_Items;
		};
	}
}

#endif
