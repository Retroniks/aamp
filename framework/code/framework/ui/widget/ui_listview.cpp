// ----------------------------------------------------------------
// File: ui_listview.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_listview.h"

F_CLASS_REGISTER(FListView);

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FListView::Construct()
{
	LSuperClass::Construct();

	m_VerticalScrollBar = New<FScrollBarVertical>();
	m_VerticalScrollBar->SetStyle("FListView.VerticalScrollBar");
	m_StackLayout = New<FStackLayout>();
	m_StackLayout->SetStyle("FListView.StackLayout");
	m_StackLayout->SetScrollBar(m_VerticalScrollBar);

	FDockLayout::AddChild(m_VerticalScrollBar, FDockLayout::DOCK_RIGHT);
	FDockLayout::AddChild(m_StackLayout, FDockLayout::DOCK_FILL);
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FListView::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_StackLayout->Setup(Properties.GetMap("ListView.StackLayout"));
	m_VerticalScrollBar->Setup(Properties.GetMap("ListView.ScrollBar"));

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FListView::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	if (!GetStyle(pStyleSheet).m_BrushName.IsValidKey())
		pStyleSheet->PaintBrush(pCanvas, "ListView", Rect);
}

// ----------------------------------------------------------------
// Function:	Rearrange
// Description:	N/A
// ----------------------------------------------------------------
void FListView::Rearrange(bool bRepaint)
{
	LSuperClass::Rearrange(bRepaint);

	if (m_StackLayout)
		m_StackLayout->Rearrange();
}

// ----------------------------------------------------------------
// Function:	ClearList
// Description:	N/A
// ----------------------------------------------------------------
void FListView::ClearList()
{
	Rearrange();

	m_StackLayout->RemoveAllChildren();
	m_VerticalScrollBar->SetWindowPosition(0);
}

// ----------------------------------------------------------------
// Function:	SwapListItems
// Description:	N/A
// ----------------------------------------------------------------
void FListView::SwapListItems(FArray<FSharedPtr<FWidget>>& rItems, bool bResetScroll)
{
	Rearrange();

	m_StackLayout->SwapChildren(rItems);

	if (GetNumListItems() == 0 || bResetScroll)
		m_VerticalScrollBar->SetWindowPosition(0);
}

// ----------------------------------------------------------------
// Function:	AddListItem
// Description:	N/A
// ----------------------------------------------------------------
void FListView::AddListItem(const FSharedPtr<FWidget>& Widget)
{
	Rearrange();

	m_StackLayout->AddChild(Widget);
}

// ----------------------------------------------------------------
// Function:	RemoveListItem
// Description:	N/A
// ----------------------------------------------------------------
bool FListView::RemoveListItem(const FSharedPtr<FWidget>& Widget)
{
	Rearrange();

	return m_StackLayout->RemoveChild(Widget);
}

// ----------------------------------------------------------------
// Function:	RemoveListItem
// Description:	N/A
// ----------------------------------------------------------------
void FListView::RemoveListItem(int iItem)
{
	Rearrange();

	m_StackLayout->RemoveChild(iItem);
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description:	N/A
// ----------------------------------------------------------------
void FListView::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	m_StackLayout->AddChildFromProperties(Widget, Properties);
}
