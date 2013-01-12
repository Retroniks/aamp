// ----------------------------------------------------------------
// File: ui_docklayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "ui_docklayout.h"

const char* DockEnumStr[] = { "top", "left", "right", "bottom", "fill", nullptr };

F_CLASS_REGISTER(FDockLayout);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FDockLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
	FCanvasRect ChildRect;

	int nChildren = m_Children.GetLength();
	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		LDock Dock = m_ChildrenDock[i];
		ivec2 DesiredSize;

		ChildRect = LayoutRect;

		switch (Dock)
		{
		case DOCK_TOP:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions());
			LayoutRect.MoveTopEdge(DesiredSize[1]);
			ChildRect.SetBottom(LayoutRect.GetTop());
			break;
		case DOCK_LEFT:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions());
			LayoutRect.MoveLeftEdge(DesiredSize[0]);
			ChildRect.SetRight(LayoutRect.GetLeft());
			break;
		case DOCK_BOTTOM:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions());
			LayoutRect.MoveBottomEdge(-DesiredSize[1]);
			ChildRect.SetTop(LayoutRect.GetBottom());
			break;
		case DOCK_RIGHT:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions());
			LayoutRect.MoveRightEdge(-DesiredSize[0]);
			ChildRect.SetLeft(LayoutRect.GetRight());
			break;
		case DOCK_FILL:
			i = nChildren; // Break loop
			break;
		}

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, pChild, ChildRect);

		// If no space is left just return	
		if (LayoutRect.GetWidth() == 0 || LayoutRect.GetHeight() == 0)
			return;
	}
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FDockLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	LDock Dock = Properties.ParseEnum<LDock>("LAYOUTDOCK", DockEnumStr, DOCK_UNASSIGNED);

	AddChild(Widget, Dock);
}

// ----------------------------------------------------------------
// Function:	AddChild
// Description: N/A
// ----------------------------------------------------------------
void FDockLayout::AddChild(const FSharedPtr<FWidget>& Widget, LDock Dock)
{
	if (Dock != DOCK_UNASSIGNED)
	{
		m_Children.PushBack(Widget);
		m_ChildrenDock.PushBack(Dock);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FDockLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const int nChildren = m_Children.GetLength();

	F_BREAKPOINT;
	for (int i = 0; i < nChildren; i++)
	{
		LDock Dock = m_ChildrenDock[i];
	}

	return ivec2(0, 0);
}
