// ----------------------------------------------------------------
// File: ui_listview.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/ui/layout/ui_docklayout.h>
#include <framework/ui/layout/ui_stacklayout.h>
#include <framework/ui/widget/ui_scrollbar.h>

// ----------------------------------------------------------------
// Class:		FListView
// Description:	N/A
// ----------------------------------------------------------------
class FListView : public FDockLayout
{
	F_CLASS_DECLARE(FListView, FDockLayout);

public:
	// Construct list view
	virtual void Construct() override;
	// Setup list view
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint list view
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Rearrange stack layout
	virtual void Rearrange(bool bRepaint = true) override;

	// Clear all items from the list
	void ClearList();
	// Replace all items with the widgets in the array, which receives the previous items so the caller can release them later
	void SwapListItems(FArray<FSharedPtr<FWidget>>& rItems);
	// Add an item to the end of the list
	void AddListItem(const FSharedPtr<FWidget>& Widget);
	// Remove item and returns true if successful
	bool RemoveListItem(const FSharedPtr<FWidget>& Widget);
	// Remove item with the specified index
	void RemoveListItem(int iItem);
	// Return the number of items in the list
	int GetNumListItems() const { return m_StackLayout->GetNumChildren(); }
	// Return a list item by index
	FSharedPtr<FWidget> GetListItem(int iItem) { return m_StackLayout->GetChild(iItem); }

	// Scroll to item
	void ScrollTo(int iItem) { m_StackLayout->ScrollTo(iItem); }
	// Scroll to item
	void ScrollTo(const FSharedPtr<FWidget>& Widget) { m_StackLayout->ScrollTo(Widget); }

private:
	// Adds a child to the stack panel
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;

private:
	FSharedPtr<FStackLayout> m_StackLayout;
	FSharedPtr<FScrollBarVertical> m_VerticalScrollBar;
};
