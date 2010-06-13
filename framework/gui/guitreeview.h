// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guitreeview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_TREEVIEW
#define FRAMEWORK_GTK_TREEVIEW

#include <framework/base/registry.h>
#include "guilistview.h"
#include "guisystem.h"
#include "guievent.h"

class FCanvas;

class CGTK_Skin;
class CGTK_ScrollBar;
class CGTK_TreeView;
class CGTK_TreeViewItem;
class CGTK_VerticalScrollBar;

typedef FWeakPtr<CGTK_TreeView> CGTK_TreeViewWP;
typedef FSharedPtr<CGTK_TreeView> CGTK_TreeViewSP;
typedef FWeakPtr<CGTK_TreeViewItem> CGTK_TreeViewItemWP;
typedef FSharedPtr<CGTK_TreeViewItem> CGTK_TreeViewItemSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_TreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_TreeViewItem : public CGTK_ListViewItem
{
	F_CLASS_DECLARE(CGTK_TreeViewItem, CGTK_ListViewItem);

	friend class CGTK_TreeView;

public:
	CGTK_TreeViewItem(const FString &Text, int IconIndex);

	void						Initialize();
	void						OnPaint(FCanvas* pCanvas);

	bool						TryDragAndDrop(CDragAndDropSP &);

	bool						OnMouseClick(const CMouse &, int Button);
	bool						OnMouseDblClick(const CMouse &, int Button);

	void						SetText(const FString &Text)				{ m_Text = Text; }
	void						SetOwner(const CGTK_TreeViewWP &Owner)		{ m_Owner = Owner; }
	void						SetUnfolded(bool bUnfolded)					{ m_bUnfolded = bUnfolded; }

	const FString&				GetText() const								{ return m_Text; }
	ivec2						GetIconOffset() const;
	ivec2						GetTextOffset() const;
	bool						IsUnfolded() const							{ return m_bUnfolded; }

private:
	void						RebuildItemList();

private:
	bool						m_bUnfolded;
	int							m_IconIndex;
	int							m_Indentation;

	FString						m_Text;
	CGTK_SkinPart				m_SkinPart_Expand;
	CGTK_SkinPart				m_SkinPart_Contract;
	FWeakPtr<CGTK_TreeView> 	m_Owner;
	FArray<CGTK_TreeViewItemSP>	m_Items;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGTK_TreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_TreeView : public CGTK_Element
{
	F_CLASS_DECLARE(CGTK_TreeView, CGTK_Element);

	typedef FSharedPtr<CGTK_ListView> CListViewSP;
	typedef FSignal1<CGTK_SelectEvent> CSignalSelect;
	typedef const FArray<CGTK_TreeViewItemWP> CTreeViewItemConstArray;

public:
	CGTK_TreeView();
	~CGTK_TreeView();

	void						Initialize();
	void						SetProperties(const FRegistry<> &);

	void						Clear();
	void						Select(const CGTK_TreeViewItemSP &);
	void						RebuildItemList();

	void						AddItem(const CGTK_TreeViewItemSP &Item, CGTK_TreeViewItemSP Parent = CGTK_TreeViewItemSP());
	void						RemoveItem(int Index);
	void						RemoveItem(const CGTK_TreeViewItemSP &Parent, int Index);

	void						SetSize(const ivec2 &Size);
	
	CGTK_TreeViewItemWP			GetSelectedItem();
	CTreeViewItemConstArray&	GetItemArray() const { return m_AllItems; }

	CSignalSelect				Signal_OnSelect;
	CSignalSelect				Signal_OnDeselect;

private:
	void						RebuildItemList(const CGTK_TreeViewItemSP &, int Indentation);

private:
	CListViewSP					m_ListView;
	FArray<CGTK_TreeViewItemSP>	m_RootItems;
	FArray<CGTK_TreeViewItemWP>	m_AllItems;
};

#endif
