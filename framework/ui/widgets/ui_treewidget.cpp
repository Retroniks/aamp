// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_treewidget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/math/mathutil.h>
#include <framework/ui/ui_style.h>
#include "ui_treewidget.h"

F_CLASS_REGISTER(FTreeWidget);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidgetState::OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	if (m_State == STATE_EXPANDED)
		pStyle->PaintBrush(pCanvas, "TREEVIEW.COLLAPSE", Rect);
	else if (m_State == STATE_COLLAPSED)
		pStyle->PaintBrush(pCanvas, "TREEVIEW.EXPAND", Rect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTreeWidgetState::OnMouseClick(const FArrangedWidget&, const FInputState&, int Button)
{
	if (m_State == STATE_COLLAPSED)
		m_State = STATE_EXPANDED;
	else
		m_State = STATE_COLLAPSED;

	m_ChangedTime.Snapshot();

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTreeWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTreeWidget::FTreeWidget()
{
	m_State = FClassFactory::Create<FTreeWidgetState>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidget::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();
	FCanvasRect ChildRect;

	ivec2 WidgetDesiredSize = m_Widget->GetDesiredSize(pStyle, LayoutRect);

	// Arrange expand/collapse button
	{
		const FUIBrush* pBrush = pStyle->FindBrush("TREEVIEW.COLLAPSE");
		FCanvasRect ButtonRect = FCanvasRect::SizeConstruct(LayoutRect.GetLeft(), LayoutRect.GetTop(), pBrush->GetWidth(), WidgetDesiredSize.y);

		if (m_Children.IsNonEmpty())
			rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_State, ButtonRect);

		LayoutRect.MoveLeft(ButtonRect.GetWidth());
	}

	// Arrange widget
	{	
		ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), WidgetDesiredSize.y);
		ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);
		ChildRect = m_Widget->Align(pStyle, ChildRect);
		rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_Widget, ChildRect);
	}

	// Arrange children
	if (ChildRect.GetHeight() < LayoutRect.GetHeight())
	{
		int VerticalOffset = ChildRect.GetHeight();

		const int nChildren = m_Children.GetLength();
		for (int i = 0; i < nChildren; i++)
		{
			FWidget* pChild = m_Children[i];

			ivec2 DesiredSize = pChild->GetDesiredSize(pStyle, LayoutRect);

			ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), DesiredSize.y);
			ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP, 0, VerticalOffset);
			ChildRect = pChild->Align(pStyle, ChildRect);
			rArrangedWidget.ArrangeChild(pStyle, rAllocator, pChild, ChildRect);

			VerticalOffset += ChildRect.GetHeight();
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidget::AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey&)
{
	if (m_Widget)
	{
		FSharedPtr<FTreeWidget> TreeWidget = FClassFactory::Create<FTreeWidget>();
		TreeWidget->SetWidget(Widget);
		m_Children.PushBack(TreeWidget);
	}
	else
		m_Widget = Widget;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTreeWidget::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	int Height = m_Widget->GetDesiredSize(pStyle, LayoutRect).y;

	bool bCollapsed = m_State->GetState() == FTreeWidgetState::STATE_COLLAPSED;
	FTime TimeSinceChange = m_State->GetTimeSinceStateChange();

	if (!bCollapsed || bCollapsed && TimeSinceChange > 0.0)
	{
		// Measure children
		int ChildrenHeight = 0;
		for (int i = m_Children.GetLength(); i--;)
			ChildrenHeight += m_Children[i]->GetDesiredSize(pStyle, LayoutRect).y;

		// Add some expand/collapse animation
		TimeSinceChange = FSaturate(TimeSinceChange * 4.0);
		//TimeSinceChange = FMath::SmoothStep(TimeSinceChange);
		TimeSinceChange = 1.0 - TimeSinceChange;
		TimeSinceChange *= TimeSinceChange;
		TimeSinceChange = 1.0 - TimeSinceChange;

		if (bCollapsed)
			TimeSinceChange = 1.0 - TimeSinceChange;

		Height += int(TimeSinceChange * ChildrenHeight);
	}

	return ivec2(LayoutRect.GetWidth(), Height);
}
