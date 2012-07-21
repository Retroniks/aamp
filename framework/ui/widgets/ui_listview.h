// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_listview.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/string.h>
#include <framework/ui/panels/ui_dockpanel.h>
#include <framework/ui/panels/ui_stackpanel.h>
#include <framework/ui/widgets/ui_scrollbar.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FListView
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FListView : public FDockPanel
{
	F_CLASS_DECLARE(FListView, FDockPanel);

public:
	FListView();
	~FListView() { }

	// Construct list view
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint list view
	virtual void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	////
	//virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	////
	//virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	////
	//virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);
	// 
	virtual bool OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta);

	// Clear all items from the list
	void ClearList() { m_StackPanel->RemoveAllChildren(); }
	// Adds an item to the end of the list
	void AddListItem(const FSharedPtr<FWidget>& Widget) { m_StackPanel->AddChildFromProperties(Widget); }
	// Removes the item with the specified index
	void RemoveListItem(int iItem) { m_StackPanel->RemoveChild(iItem); }
	// Returns the number of items in the list
	int GetNumListItems() const { return m_StackPanel->GetNumChildren(); }

private:
	// Adds a child to the stack panel
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

private:
	FSharedPtr<FStackPanel> m_StackPanel;
	FSharedPtr<FScrollBarVertical> m_VerticalScrollBar;
};
