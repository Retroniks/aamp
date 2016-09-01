// ----------------------------------------------------------------
// File: ui_listview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_listview.h"

F_CLASS_REGISTER(FListView);

// ----------------------------------------------------------------
// Function:	FListView
// Description: N/A
// ----------------------------------------------------------------
FListView::FListView()
{
	m_VerticalScrollBar = FClassFactory::Create<FScrollBarVertical>();
	m_VerticalScrollBar->SetStyle("FLISTVIEW.VERTICALSCROLLBAR");
	m_StackLayout = FClassFactory::Create<FStackLayout>();
	m_StackLayout->SetStyle("FLISTVIEW.STACKLAYOUT");
	m_StackLayout->SetScrollBar(m_VerticalScrollBar);

	FDockLayout::AddChild(m_VerticalScrollBar, FDockLayout::DOCK_RIGHT);
	FDockLayout::AddChild(m_StackLayout, FDockLayout::DOCK_FILL);
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FListView::Construct(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_StackLayout->Construct(Properties.GetMap("LISTVIEW.STACKLAYOUT"));
	m_VerticalScrollBar->Construct(Properties.GetMap("LISTVIEW.SCROLLBAR"));

	if (Properties.GetPropertyValue("BSAMEHEIGHTOPTIMIZATION", false))
		m_StackLayout->SetSameHeightOptimization(true);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FListView::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	pStyleSheet->PaintBrush(pCanvas, "LISTVIEW", Rect);
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FListView::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	m_StackLayout->AddChildFromProperties(Widget, Properties);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FListView::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return LayoutSize;
}

// ----------------------------------------------------------------
// Function:	OnMouseWheel
// Description: N/A
// ----------------------------------------------------------------
bool FListView::OnMouseWheel(const FInputState& InputState, int Delta)
{
	return m_VerticalScrollBar->OnMouseWheel(InputState, Delta);
}
