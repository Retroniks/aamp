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
	class CGuiSkin;
	class CGuiScrollBar;
	class CGuiTreeViewItem;
	class CGuiRenderAdapter;
	class CGuiVerticalScrollBar;

	typedef TSharedPtr<CGuiTreeViewItem> CGuiTreeViewItemSPtr;

	// Tree view item
	class CGuiTreeViewItem : public CGuiListViewItem
	{
		RTTI_SINGLE_INHERITANCE(CGuiTreeViewItem, CGuiListViewItem);

		friend class CGuiTreeView;

	public:
		CGuiTreeViewItem(const CString &Text, int IconIndex);

		void				Initialize();
		void				Draw();

		bool				OnMouseDown(const ivec2 &MousePosition, int Button);
		void				SetOwner(const TWeakPtr<CGuiTreeView> &Owner) { m_Owner = Owner; }

		bool				IsExpanded()	const	{ return m_Expanded; }
		const CString&		GetText()		const	{ return m_Text; }
		ivec2				GetIconOffset()	const;
		ivec2				GetTextOffset()	const;

	private:
		void				RebuildItemList();

	private:
		bool				m_Expanded;

		int					m_IconIndex;
		int					m_Indentation;

		CString				m_Text;
		CGuiSkin::CImage	m_ExpandImage;
		CGuiSkin::CImage	m_ContractImage;
		TWeakPtr<CGuiTreeView> m_Owner;
		TArray<CGuiTreeViewItemSPtr> m_Items;
	};

	// Tree View
	class CGuiTreeView : public CGuiElement
	{
		typedef TSharedPtr<CGuiListView> CGuiListViewSPtr;

		RTTI_SINGLE_INHERITANCE(CGuiTreeView, CGuiElement);

	public:
		CGuiTreeView();
		~CGuiTreeView();

		void				Initialize();
		void				SetProperties(const CPropertyContainer &);

		void				Clear();
		void				AddItem(const CGuiTreeViewItemSPtr &Item);
		void				AddItem(const CGuiTreeViewItemSPtr &Parent, const CGuiTreeViewItemSPtr &Item);
		void				RemoveItem(int Index);
		void				RemoveItem(const CGuiTreeViewItemSPtr &Parent, int Index);

		void				RebuildItemList();

	private:
		void				RebuildItemList(const CGuiTreeViewItemSPtr &, int Indentation);

	private:
		CGuiListViewSPtr	m_ListView;
		TArray<CGuiTreeViewItemSPtr> m_Items;
	};
}

#endif
