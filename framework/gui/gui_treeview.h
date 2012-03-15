// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_treeview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include "gui_listview.h"
#include "gui_root.h"
#include "gui_event.h"

class FCanvas;
class FGUISkin;
class FGUIScrollBar;
class FGUITreeView;
class FGUITreeViewItem;
class FGUIScrollBarVertical;

typedef FWeakPtr<FGUITreeView> FGUITreeViewWP;
typedef FSharedPtr<FGUITreeView> FGUITreeViewSP;
typedef FWeakPtr<FGUITreeViewItem> FGUITreeViewItemWP;
typedef FSharedPtr<FGUITreeViewItem> FGUITreeViewItemSP;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUITreeViewItem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUITreeViewItem : public FGUIListViewItem
{
	F_CLASS_DECLARE(FGUITreeViewItem, FGUIListViewItem);

	friend class FGUITreeView;

public:
	FGUITreeViewItem(const FString& Text, int IconIndex);

	void OnCreate(FGUIRoot* pRoot);
	void OnPaint(FCanvas* pCanvas);

	bool TryDragAndDrop(FDragAndDropSP&);

	bool OnMouseClick(const FInputState&, int Button);
	bool OnMouseDblClick(const FInputState&, int Button);

	void SetText(const FString& Text) { m_Text = Text; }
	void SetOwner(const FGUITreeViewWP& Owner) { m_Owner = Owner; }
	void SetUnfolded(bool bUnfolded) { m_bUnfolded = bUnfolded; }

	const FString& GetText() const { return m_Text; }
	ivec2 GetIconOffset() const;
	ivec2 GetTextOffset() const;
	bool IsUnfolded() const { return m_bUnfolded; }

private:
	void RebuildItemList();

private:
	bool m_bUnfolded;
	int m_IconIndex;
	int m_Indentation;

	FString m_Text;
	FGUISkinPart m_SkinPart_Expand;
	FGUISkinPart m_SkinPart_Contract;
	FWeakPtr<FGUITreeView> m_Owner;
	FArray<FGUITreeViewItemSP> m_Items;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUITreeView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUITreeView : public FGUIElement
{
	F_CLASS_DECLARE(FGUITreeView, FGUIElement);

	typedef FSharedPtr<FGUIListView> LListViewSP;
	typedef FSignal1<FGUISelectEvent> LSignalSelect;
	typedef const FArray<FGUITreeViewItemWP> LTreeViewItemConstArray;

public:
	FGUITreeView();
	~FGUITreeView();

	void OnCreate(FGUIRoot* pRoot);
	void OnProperties(const FPropertyTreeHashKey& );

	void Clear();
	void Select(const FGUITreeViewItemSP&);
	void RebuildItemList();

	void AddItem(const FGUITreeViewItemSP& Item, FGUITreeViewItemSP Parent = FGUITreeViewItemSP());
	void RemoveItem(int Index);
	void RemoveItem(const FGUITreeViewItemSP& Parent, int Index);

	void SetSize(const ivec2& Size);

	FGUITreeViewItemWP GetSelectedItem();
	LTreeViewItemConstArray& GetItemArray() const { return m_AllItems; }

	LSignalSelect m_Signal_OnSelect;
	LSignalSelect m_Signal_OnDeselect;

private:
	void RebuildItemList(const FGUITreeViewItemSP&, int Indentation);

private:
	LListViewSP m_ListView;
	FArray<FGUITreeViewItemSP> m_RootItems;
	FArray<FGUITreeViewItemWP> m_AllItems;
};
