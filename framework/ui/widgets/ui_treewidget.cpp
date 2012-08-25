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
	LSuperClass::OnPaint(pStyle, pCanvas, Rect, PaintFlags);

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
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyle);
	FCanvasRect ChildRect;

	const int nChildren = m_Children.GetLength();

	if (m_Widget)
	{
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
			rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_Widget, ChildRect);
		}
	}

	// Arrange children
	if (ChildRect.GetHeight() < LayoutRect.GetHeight())
	{
		int VerticalOffset = ChildRect.GetHeight();

		for (int i = 0; i < nChildren; i++)
		{
			FWidget* pChild = m_Children[i];

			ivec2 DesiredSize = pChild->GetDesiredSize(pStyle, LayoutRect);

			ChildRect = FCanvasRect::SizeConstruct(LayoutRect.GetWidth(), DesiredSize.y);
			ChildRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP, 0, VerticalOffset);
			rArrangedWidget.ArrangeChild(pStyle, rAllocator, pChild, ChildRect);

			VerticalOffset += ChildRect.GetHeight();
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidget::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey&)
{
	if (m_Widget)
	{
		if (!Widget->IsClass<FTreeWidget>())
		{
			FSharedPtr<FTreeWidget> TreeWidget = FClassFactory::Create<FTreeWidget>();
			TreeWidget->SetWidget(Widget);
			AddChild(TreeWidget);
		}
		else
			AddChild(Widget);
	}
	else
		SetWidget(Widget);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FTreeWidget::GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const
{
	int Height = 0;

	if (m_Widget)
		Height += m_Widget->GetDesiredSize(pStyle, LayoutRect).y;

	bool bCollapsed = m_Widget && m_State->GetState() == FTreeWidgetState::STATE_COLLAPSED;
	FTime TimeSinceChange = m_State->GetTimeSinceStateChange();

	if (!bCollapsed || bCollapsed && TimeSinceChange > 0.0)
	{
		// Measure children
		int ChildrenHeight = 0;
		for (int i = m_Children.GetLength(); i--;)
			ChildrenHeight += m_Children[i]->GetDesiredSize(pStyle, LayoutRect).y;

		// Animate some
		fp32 AnimTime = FMath::SinStep(0.0f, 0.2f, (fp32)TimeSinceChange);

		if (bCollapsed)
			AnimTime = 1.0f - AnimTime;

		Height += int(AnimTime * ChildrenHeight);
	}

	return ivec2(LayoutRect.GetWidth(), Height);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidget::Clear()
{
	m_Widget.Reset();
	m_Children.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTreeWidget::AddChild(const FSharedPtr<FWidget>& Widget)
{
	m_Children.PushBack(Widget);
}
