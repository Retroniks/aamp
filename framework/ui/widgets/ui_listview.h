// ----------------------------------------------------------------
// File: ui_listview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/string.h>
#include <framework/ui/layouts/ui_docklayout.h>
#include <framework/ui/layouts/ui_stacklayout.h>
#include <framework/ui/widgets/ui_scrollbar.h>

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
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint list view
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	////
	//virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	////
	//virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	////
	//virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);
	// 
	virtual bool OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta);

	// Clear all items from the list
	void ClearList() { m_StackLayout->RemoveAllChildren(); }
	// Adds an item to the end of the list
	void AddListItem(const FSharedPtr<FWidget>& Widget) { m_StackLayout->AddChildFromProperties(Widget); }
	// Removes the item with the specified index
	void RemoveListItem(int iItem) { m_StackLayout->RemoveChild(iItem); }
	// Returns the number of items in the list
	int GetNumListItems() const { return m_StackLayout->GetNumChildren(); }
	// Returns a list item by index
	FSharedPtr<FWidget> GetListItem(int iIndex) { return m_StackLayout->GetChild(iIndex); }

private:
	// Adds a child to the stack panel
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	FSharedPtr<FStackLayout> m_StackLayout;
	FSharedPtr<FScrollBarVertical> m_VerticalScrollBar;
};
