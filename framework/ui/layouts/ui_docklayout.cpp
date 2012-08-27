// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_docklayout.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "ui_docklayout.h"

const char* DockEnumStr[] = { "top", "left", "right", "bottom", "fill", 0x0 };

F_CLASS_REGISTER(FDockLayout);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FDockLayout::OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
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
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, ChildRect);
			LayoutRect.MoveTop(DesiredSize[1]);
			ChildRect.SetBottom(LayoutRect.GetTop());
			break;
		case DOCK_LEFT:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, ChildRect);
			LayoutRect.MoveLeft(DesiredSize[0]);
			ChildRect.SetRight(LayoutRect.GetLeft());
			break;
		case DOCK_BOTTOM:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, ChildRect);
			LayoutRect.MoveBottom(-DesiredSize[1]);
			ChildRect.SetTop(LayoutRect.GetBottom());
			break;
		case DOCK_RIGHT:
			DesiredSize = pChild->GetDesiredSize(pStyleSheet, ChildRect);
			LayoutRect.MoveRight(-DesiredSize[0]);
			ChildRect.SetLeft(LayoutRect.GetRight());
			break;
		case DOCK_FILL:
			i = nChildren; // Break loop
			break;
		}

		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, pChild, ChildRect);

		// If no space is left just return	
		if (LayoutRect.GetWidth() == 0 || LayoutRect.GetHeight() == 0)
			return;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FDockLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	LDock Dock = Properties.ParseEnum<LDock>("LAYOUTDOCK", DockEnumStr, DOCK_UNASSIGNED);

	AddChildFromProperties(Widget, Dock);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FDockLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, LDock Dock)
{
	if (Dock != DOCK_UNASSIGNED)
	{
		m_Children.PushBack(Widget);
		m_ChildrenDock.PushBack(Dock);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FDockLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	const int nChildren = m_Children.GetLength();

	F_BREAKPOINT;
	for (int i = 0; i < nChildren; i++)
	{
		LDock Dock = m_ChildrenDock[i];
	}

	return ivec2(0, 0);
}
