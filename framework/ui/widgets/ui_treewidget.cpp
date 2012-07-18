// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_treewidget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_style.h>
#include "ui_treewidget.h"

F_CLASS_REGISTER(FTreeWidget);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidgetState::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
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
void FTreeWidget::OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect();
	FCanvasRect ChildRect;

	ivec2 WidgetDesiredSize = m_Widget->GetDesiredSize(pStyle, LayoutRect);

	// Arrange expand/collapse button
	{
		const FUIBrush* pBrush = pStyle->FindBrush("TREEVIEW.COLLAPSE");
		FCanvasRect ButtonRect = FCanvasRect::SizeConstruct(LayoutRect.GetLeft(), LayoutRect.GetTop(), pBrush->GetWidth(), WidgetDesiredSize.y);

		if (m_Children.IsNonEmpty())
			rArrangedWidget.ArrangeChild(pStyle, m_State, ButtonRect);

		LayoutRect.MoveLeft(ButtonRect.GetWidth());
	}

	// Arrange widget
	{	
		ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), WidgetDesiredSize.y);
		ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP);
		ChildRect = m_Widget->Align(pStyle, ChildRect);
		rArrangedWidget.ArrangeChild(pStyle, m_Widget, ChildRect);
	}

	// Arrange children
	if (m_State->GetState() == FTreeWidgetState::STATE_EXPANDED)
	{
		int VerticalOffset = ChildRect.GetHeight();

		for (int i = m_Children.GetLength(); i--;)
		{
			FWidget* pChild = m_Children[i];

			ivec2 DesiredSize = pChild->GetDesiredSize(pStyle, LayoutRect);

			ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), DesiredSize.y);
			ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP, 0, VerticalOffset);
			ChildRect = m_Widget->Align(pStyle, ChildRect);
			rArrangedWidget.ArrangeChild(pStyle, pChild, ChildRect);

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
		FSharedPtr<FTreeWidget> TreeWidget(FNew FTreeWidget);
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
ivec2 FTreeWidget::GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	int Height = m_Widget->GetDesiredSize(pStyle, LayoutRect).y;

	if (m_State->GetState() == FTreeWidgetState::STATE_EXPANDED)
	{
		for (int i = m_Children.GetLength(); i--;)
			Height += m_Children[i]->GetDesiredSize(pStyle, LayoutRect).y;
	}

	return ivec2(LayoutRect.GetWidth(), Height);
}
