// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_dockpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "ui_panel.h"

const char* DockEnumStr[] = { "top", "left", "right", "bottom", "fill", 0x0 };

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FDockPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FDockPanel : public FPanel
{
	F_CLASS_DECLARE(FDockPanel, FPanel);

	enum LDock
	{
		DOCK_TOP,
		DOCK_LEFT,
		DOCK_RIGHT,
		DOCK_BOTTOM,
		DOCK_FILL,
		DOCK_UNASSIGNED,
	};

public:
	// Arrange children
	virtual void OnArrange(FUIStyle*, FArrangedWidget&);
	// Adds a child
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);

private:
	FArrayPOD<LDock> m_ChildrenDock;
	FArray< FSharedPtr<FWidget> > m_Children;
};

F_CLASS_REGISTER(FDockPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FDockPanel::OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget)
{
	FCanvasRect Rect = rArrangedWidget.GetChildRect();
	FCanvasRect ChildRect;

	int nChildren = m_Children.GetLength();
	for (int i = 0; i < nChildren; i++)
	{
		FWidget* pChild = m_Children[i];
		LDock Dock = m_ChildrenDock[i];
		ivec2 DesiredSize;

		ChildRect = Rect;

		switch (Dock)
		{
		case DOCK_TOP:
			DesiredSize = pChild->GetDesiredSize(pStyle);
			Rect.MoveTop(DesiredSize[1]);
			ChildRect.SetBottom(Rect.GetTop());
			break;
		case DOCK_LEFT:
			DesiredSize = pChild->GetDesiredSize(pStyle);
			Rect.MoveLeft(DesiredSize[0]);
			ChildRect.SetRight(Rect.GetLeft());
			break;
		case DOCK_BOTTOM:
			DesiredSize = pChild->GetDesiredSize(pStyle);
			Rect.MoveBottom(-DesiredSize[1]);
			ChildRect.SetTop(Rect.GetBottom());
			break;
		case DOCK_RIGHT:
			DesiredSize = pChild->GetDesiredSize(pStyle);
			Rect.MoveRight(-DesiredSize[0]);
			ChildRect.SetLeft(Rect.GetRight());
			break;
		case DOCK_FILL:
			i = nChildren; // Break loop
			break;
		}

		rArrangedWidget.ArrangeChild(pStyle, pChild, ChildRect);
	
		// If no space is left just return	
		if (Rect.GetWidth() == 0 || Rect.GetHeight() == 0)
			return;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FDockPanel::AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	LDock Dock = Properties.ParseEnum<LDock>("LAYOUTDOCK", DockEnumStr, DOCK_UNASSIGNED);

	if (Dock != DOCK_UNASSIGNED)
	{
		m_Children.PushBack(Widget);
		m_ChildrenDock.PushBack(Dock);
	}
}
