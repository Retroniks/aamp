// ----------------------------------------------------------------
// File: guitreeview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_GUI_TREEVIEW
#define FRAMEWORK_GUI_TREEVIEW

#include <framework/base/propertycontainer.h>
#include "guidraganddrop.h"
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
	public:

	private:
		CTextureSPtr m_Icon;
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
		void				Draw();

	private:
		CGuiListViewSPtr	m_ListView;
		TArray<CGuiTreeViewItemSPtr> m_Items;
	};
}

#endif
