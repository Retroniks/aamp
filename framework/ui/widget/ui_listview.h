// ----------------------------------------------------------------
// File: ui_listview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/ui/layout/ui_docklayout.h>
#include <framework/ui/layout/ui_stacklayout.h>
#include <framework/ui/widget/ui_scrollbar.h>

// ----------------------------------------------------------------
// Class:		FListView
// Description: N/A
// ----------------------------------------------------------------
class FListView : public FDockLayout
{
	F_CLASS_DECLARE(FListView, FDockLayout);

public:
	FListView();
	~FListView() { }

	// Construct list view
	virtual bool Construct(const FPropertyMapStringKey&) override;
	// Paint list view
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Rearrange stack layout
	virtual void Rearrange(bool bRepaint = true) override;

	// Clear all items from the list
	void ClearList() { Rearrange(); m_StackLayout->RemoveAllChildren(); }
	// Add an item to the end of the list
	void AddListItem(const FSharedPtr<FWidget>& Widget) { Rearrange(); m_StackLayout->AddChild(Widget); }
	// Remove item and returns true if successful
	bool RemoveListItem(const FSharedPtr<FWidget>& Widget) { Rearrange(); return m_StackLayout->RemoveChild(Widget); }
	// Remove item with the specified index
	void RemoveListItem(int iItem) { Rearrange(); m_StackLayout->RemoveChild(iItem); }
	// Return the number of items in the list
	int GetNumListItems() const { return m_StackLayout->GetNumChildren(); }
	// Return a list item by index
	FSharedPtr<FWidget> GetListItem(int iItem) { return m_StackLayout->GetChild(iItem); }

	// Scroll to item
	void ScrollTo(int iItem) { m_StackLayout->ScrollTo(iItem); }

private:
	// Adds a child to the stack panel
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	FSharedPtr<FStackLayout> m_StackLayout;
	FSharedPtr<FScrollBarVertical> m_VerticalScrollBar;
};
