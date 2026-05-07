// ----------------------------------------------------------------
// File: ui_docklayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "ui_docklayout.h"
#include <framework/input/inputdrv.h>
#include <framework/app/cursor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>

const char* DockEnumStr[] = { "top", "left", "right", "bottom", "fill", nullptr };

F_CLASS_REGISTER(FDockLayout);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FDockLayout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_bDraggable = Properties.ReturnPropertyValue<bool>("BDRAGGABLE", false);
	m_bDragging = false;
	m_iDraggingChild = -1;

	return true;
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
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
				if (m_bDraggable)
				{
					const int Thickness = GetDividerThickness(Dock, pStyleSheet);
					const int Size = m_ChildrenOverrideSize[i] >= 0 ? m_ChildrenOverrideSize[i] : DesiredSize[1];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetHeight() - Thickness));
					m_ChildrenBasePos[i] = LayoutRect.GetTop();
					ChildRect.SetBottom(LayoutRect.GetTop() + ClampedSize);
					m_SeparatorRects[i] = LayoutRect;
					m_SeparatorRects[i].SetTop(LayoutRect.GetTop() + ClampedSize);
					m_SeparatorRects[i].SetBottom(LayoutRect.GetTop() + ClampedSize + Thickness);
					LayoutRect.TranslateTop(ClampedSize + Thickness);
				}
				else
				{
					LayoutRect.TranslateTop(DesiredSize[1]);
					ChildRect.SetBottom(LayoutRect.GetTop());
				}
				break;
			case DOCK_LEFT:
				DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), true, false);
				if (m_bDraggable)
				{
					const int Thickness = GetDividerThickness(Dock, pStyleSheet);
					const int Size = m_ChildrenOverrideSize[i] >= 0 ? m_ChildrenOverrideSize[i] : DesiredSize[0];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetWidth() - Thickness));
					m_ChildrenBasePos[i] = LayoutRect.GetLeft();
					ChildRect.SetRight(LayoutRect.GetLeft() + ClampedSize);
					m_SeparatorRects[i] = LayoutRect;
					m_SeparatorRects[i].SetLeft(LayoutRect.GetLeft() + ClampedSize);
					m_SeparatorRects[i].SetRight(LayoutRect.GetLeft() + ClampedSize + Thickness);
					LayoutRect.TranslateLeft(ClampedSize + Thickness);
				}
				else
				{
					LayoutRect.TranslateLeft(DesiredSize[0]);
					ChildRect.SetRight(LayoutRect.GetLeft());
				}
				break;
			case DOCK_BOTTOM:
				DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), false, true);
				if (m_bDraggable)
				{
					const int Thickness = GetDividerThickness(Dock, pStyleSheet);
					const int Size = m_ChildrenOverrideSize[i] >= 0 ? m_ChildrenOverrideSize[i] : DesiredSize[1];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetHeight() - Thickness));
					m_ChildrenBasePos[i] = LayoutRect.GetBottom();
					ChildRect.SetTop(LayoutRect.GetBottom() - ClampedSize);
					m_SeparatorRects[i] = LayoutRect;
					m_SeparatorRects[i].SetBottom(LayoutRect.GetBottom() - ClampedSize);
					m_SeparatorRects[i].SetTop(LayoutRect.GetBottom() - ClampedSize - Thickness);
					LayoutRect.TranslateBottom(-(ClampedSize + Thickness));
				}
				else
				{
					LayoutRect.TranslateBottom(-DesiredSize[1]);
					ChildRect.SetTop(LayoutRect.GetBottom());
				}
				break;
			case DOCK_RIGHT:
				DesiredSize = Child->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), true, false);
				if (m_bDraggable)
				{
					const int Thickness = GetDividerThickness(Dock, pStyleSheet);
					const int Size = m_ChildrenOverrideSize[i] >= 0 ? m_ChildrenOverrideSize[i] : DesiredSize[0];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetWidth() - Thickness));
					m_ChildrenBasePos[i] = LayoutRect.GetRight();
					ChildRect.SetLeft(LayoutRect.GetRight() - ClampedSize);
					m_SeparatorRects[i] = LayoutRect;
					m_SeparatorRects[i].SetRight(LayoutRect.GetRight() - ClampedSize);
					m_SeparatorRects[i].SetLeft(LayoutRect.GetRight() - ClampedSize - Thickness);
					LayoutRect.TranslateRight(-(ClampedSize + Thickness));
				}
				else
				{
					LayoutRect.TranslateRight(-DesiredSize[0]);
					ChildRect.SetLeft(LayoutRect.GetRight());
				}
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
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect&, int /*PaintFlags*/) const
{
	if (m_bDraggable)
	{
		const int nChildren = m_Children.GetNum();
		for (int i = 0; i < nChildren; i++)
		{
			if (m_ChildrenDock[i] == DOCK_FILL)
				continue;

			const LDock Dock = m_ChildrenDock[i];
			const bool bIsDragging = m_bDragging && m_iDraggingChild == i;
			const bool bHorizontal = Dock == DOCK_TOP || Dock == DOCK_BOTTOM;

			FHashKey BrushName;
			if (bHorizontal)
				BrushName = bIsDragging ? FHashKey("SPLITDIVIDER.HORIZONTAL.DRAGGING") : FHashKey("SPLITDIVIDER.HORIZONTAL");
			else
				BrushName = bIsDragging ? FHashKey("SPLITDIVIDER.VERTICAL.DRAGGING") : FHashKey("SPLITDIVIDER.VERTICAL");

			pStyleSheet->PaintBrush(pCanvas, BrushName, m_SeparatorRects[i]);
		}
	}
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FDockLayout::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	if (m_bDraggable && InputState.IsDown(F_INPUT_MOUSE_0))
	{
		const ivec2 MousePosition = InputState.GetMousePosition();
		const int nChildren = m_Children.GetNum();

		for (int i = 0; i < nChildren; i++)
		{
			if (m_ChildrenDock[i] == DOCK_FILL)
				continue;

			if (m_SeparatorRects[i].Overlaps(MousePosition))
			{
				m_bDragging = true;
				m_iDraggingChild = i;

				Repaint();
				GetUserInterface()->LockFocus(GetThis());

				return true;
			}
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FDockLayout::OnMouseRelease(const FInputState& /*InputState*/, int /*Button*/)
{
	if (m_bDragging)
	{
		m_bDragging = false;
		m_iDraggingChild = -1;

		Repaint();
		GetUserInterface()->UnlockFocus(GetThis());

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FDockLayout::OnMouseMove(const FInputState& InputState)
{
	if (m_bDragging)
	{
		const int iDraggingChild = m_iDraggingChild;
		const ivec2 MousePosition = InputState.GetMousePosition();
		int NewSize;

		switch (m_ChildrenDock[iDraggingChild])
		{
			case DOCK_TOP:
				NewSize = MousePosition.y - m_ChildrenBasePos[iDraggingChild];
				GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_NS);
				break;
			case DOCK_LEFT:
				NewSize = MousePosition.x - m_ChildrenBasePos[iDraggingChild];
				GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_EW);
				break;
			case DOCK_BOTTOM:
				NewSize = m_ChildrenBasePos[iDraggingChild] - MousePosition.y;
				GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_NS);
				break;
			case DOCK_RIGHT:
				NewSize = m_ChildrenBasePos[iDraggingChild] - MousePosition.x;
				GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_EW);
				break;
			default:
				return false;
		}

		NewSize = FMax(0, NewSize);

		if (NewSize != m_ChildrenOverrideSize[iDraggingChild])
		{
			m_ChildrenOverrideSize[iDraggingChild] = NewSize;
			Rearrange();
		}
	}
	else if (m_bDraggable)
	{
		const ivec2 MousePosition = InputState.GetMousePosition();
		const int nChildren = m_Children.GetNum();

		for (int i = 0; i < nChildren; i++)
		{
			if (m_ChildrenDock[i] == DOCK_FILL)
				continue;

			if (m_SeparatorRects[i].Overlaps(MousePosition))
			{
				const bool bVertical = m_ChildrenDock[i] == DOCK_TOP || m_ChildrenDock[i] == DOCK_BOTTOM;
				GetUserInterface()->RequestCursor(bVertical ? FSystemCursor::RESIZE_NS : FSystemCursor::RESIZE_EW);
				break;
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	const LDock Dock = Properties.ParseEnum<LDock>("LAYOUTDOCK", DockEnumStr, DOCK_UNASSIGNED);

	AddChild(Widget, Dock);
}

// ----------------------------------------------------------------
// Function:	AddChild
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::AddChild(const FSharedPtr<FWidget>& Widget, LDock Dock)
{
	if (Dock != DOCK_UNASSIGNED)
	{
		Widget->SetParent(this);

		m_Children.PushBack(Widget);
		m_ChildrenDock.PushBack(Dock);
		m_ChildrenOverrideSize.PushBack(-1);
		m_SeparatorRects.PushBack(FCanvasRect());
		m_ChildrenBasePos.PushBack(0);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FDockLayout::CalculateDesiredSize(const FStyleSheet*, FTextProcessor*, const ivec2& LayoutSize) const
{
	return LayoutSize;
}

// ----------------------------------------------------------------
// Function:	GetDividerThickness
// Description:	N/A
// ----------------------------------------------------------------
int FDockLayout::GetDividerThickness(LDock Dock, const FStyleSheet* pStyleSheet) const
{
	if (Dock == DOCK_TOP || Dock == DOCK_BOTTOM)
	{
		const int Height = pStyleSheet->FindBrush("SPLITDIVIDER.HORIZONTAL").GetHeight();
		return Height > 0 ? FMax(1, Height) : 0;
	}
	else
	{
		const int Width = pStyleSheet->FindBrush("SPLITDIVIDER.VERTICAL").GetWidth();
		return Width > 0 ? FMax(1, Width) : 0;
	}
}
