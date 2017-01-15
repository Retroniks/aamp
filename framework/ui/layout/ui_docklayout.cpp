// ----------------------------------------------------------------
// File: ui_docklayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "ui_docklayout.h"

const char* DockEnumStr[] = { "top", "left", "right", "bottom", "fill", nullptr };

F_CLASS_REGISTER(FDockLayout);

// ----------------------------------------------------------------
// Function:	Arrange
// Description: N/A
// ----------------------------------------------------------------
void FDockLayout::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	FCanvasRect LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	FCanvasRect ChildRect;

	const int nChildren = m_Children.GetNum();
	for (int i = 0; i < nChildren; i++)
	{
		const FSharedPtr<FWidget>& Child = m_Children[i];
		const LDock Dock = m_ChildrenDock[i];
		ivec2 DesiredSize;

		ChildRect = LayoutRect;

		switch (Dock)
		{
		case DOCK_TOP:
			DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), false, true);
			LayoutRect.TranslateTop(DesiredSize[1]);
			ChildRect.SetBottom(LayoutRect.GetTop());
			break;
		case DOCK_LEFT:
			DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), true, false);
			LayoutRect.TranslateLeft(DesiredSize[0]);
			ChildRect.SetRight(LayoutRect.GetLeft());
			break;
		case DOCK_BOTTOM:
			DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), false, true);
			LayoutRect.TranslateBottom(-DesiredSize[1]);
			ChildRect.SetTop(LayoutRect.GetBottom());
			break;
		case DOCK_RIGHT:
			DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), true, false);
			LayoutRect.TranslateRight(-DesiredSize[0]);
			ChildRect.SetLeft(LayoutRect.GetRight());
			break;
		case DOCK_FILL:
			i = nChildren; // Break loop
			break;
		default:
			F_ASSERT(false);
		}

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, Child, ChildRect);

		// If no space is left just return
		if (LayoutRect.GetWidth() == 0 || LayoutRect.GetHeight() == 0)
			return;
	}
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FDockLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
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
		Widget->SetParent(this);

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
	return LayoutSize;
}
