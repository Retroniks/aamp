// ----------------------------------------------------------------
// File: ui_docklayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "ui_docklayout.h"
#include <framework/base/container/string.h>
#include <framework/input/inputdrv.h>
#include <framework/app/cursor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/widget/ui_divider.h>
#include <framework/ui/ui.h>

static constexpr const char* DOCK_ENUM_STRINGS[] = { "top", "left", "right", "bottom", "fill", nullptr };

F_CLASS_REGISTER(FDockLayout);

// ----------------------------------------------------------------
// Function:	FDockLayout
// Description:	N/A
// ----------------------------------------------------------------
FDockLayout::FDockLayout()
{
}

// ----------------------------------------------------------------
// Function:	~FDockLayout
// Description:	N/A
// ----------------------------------------------------------------
FDockLayout::~FDockLayout()
{
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FDockLayout::Setup(const FPropertyMapStringKey& Properties)
{
	m_DockDragTargetZone = DOCK_UNASSIGNED;
	m_iDockDragSource = -1;
	m_bResizable = Properties.ReturnPropertyValue<bool>("bResizable", false);
	m_bDockable = Properties.ReturnPropertyValue<bool>("bDockable", false);
	m_bDockDragArmed = false;
	m_bDockDragging = false;

	// Cancel drags on the existing dividers before LSuperClass::Setup rebuilds the children
	for (LChild& rChild : m_Children)
	{
		if (rChild.m_Divider)
			rChild.m_Divider->Reset();
	}

	if (m_bResizable || m_bDockable)
		m_Flags.Add(FLAG_SAVE_USER_SETTINGS);
	else
		m_Flags.Remove(FLAG_SAVE_USER_SETTINGS);

	// Read dock assignment maps before children are created by LSuperClass::Setup
	m_DockMap = Properties.GetMap("Dock");
	m_SizeMap = Properties.GetMap("Size");
	m_OrderMap = Properties.GetMap("Order");

	if (!LSuperClass::Setup(Properties))
		return false;

	// Sort children by saved order when present
	const int nChildren = m_Children.GetNum();
	for (int i = 1; i < nChildren; i++)
	{
		for (int j = i; j > 0; j--)
		{
			const int iOrderA = m_Children[j - 1].m_iOrder;
			const int iOrderB = m_Children[j].m_iOrder;

			if (iOrderB >= 0 && (iOrderA < 0 || iOrderB < iOrderA))
				FSwap(m_Children[j], m_Children[j - 1]);
			else
				break;
		}
	}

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

	m_DockHandleHeight = FMax(0, pStyleSheet->FindBrush("DockHandle").GetHeight());

	const int nChildren = m_Children.GetNum();
	for (int i = 0; i < nChildren; i++)
	{
		LChild& rChild = m_Children[i];
		ivec2 DesiredSize;
		FCanvasRect SeparatorRect;

		const LDock Dock = rChild.m_Dock;
		const bool bHasDivider = m_bResizable && Dock != DOCK_FILL && rChild.m_Divider;

		ChildRect = LayoutRect;

		if (bHasDivider)
		{
			// Re-docking changes the direction of motion, so the axis is assigned every arrange
			rChild.m_Divider->SetAxis(Dock == DOCK_TOP || Dock == DOCK_BOTTOM ? FDivider::AXIS_VERTICAL : FDivider::AXIS_HORIZONTAL);

			// Pull the dragged size before it is used to compute the child rectangle below
			if (rChild.m_Divider->IsDragging())
			{
				const int Coordinate = rChild.m_Divider->GetDragCoordinate(pStyleSheet);
				const bool bFromLowEdge = Dock == DOCK_TOP || Dock == DOCK_LEFT;

				rChild.m_OverrideSize = FMax(0, bFromLowEdge ? Coordinate - rChild.m_BasePosition : rChild.m_BasePosition - Coordinate);
			}
		}

		const int Thickness = bHasDivider ? rChild.m_Divider->GetThickness(pStyleSheet) : 0;

		switch (Dock)
		{
			case DOCK_TOP:
				DesiredSize = rChild.m_Widget->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), false, true);
				if (m_bResizable)
				{
					const int Size = rChild.m_OverrideSize >= 0 ? rChild.m_OverrideSize : DesiredSize[1];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetHeight() - Thickness));

					rChild.m_BasePosition = LayoutRect.GetTop();
					ChildRect.SetBottom(LayoutRect.GetTop() + ClampedSize);
					SeparatorRect = LayoutRect;
					SeparatorRect.SetTop(LayoutRect.GetTop() + ClampedSize);
					SeparatorRect.SetBottom(LayoutRect.GetTop() + ClampedSize + Thickness);
					LayoutRect.TranslateTop(ClampedSize + Thickness);
				}
				else
				{
					LayoutRect.TranslateTop(DesiredSize[1]);
					ChildRect.SetBottom(LayoutRect.GetTop());
				}
				break;
			case DOCK_LEFT:
				DesiredSize = rChild.m_Widget->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), true, false);
				if (m_bResizable)
				{
					const int Size = rChild.m_OverrideSize >= 0 ? rChild.m_OverrideSize : DesiredSize[0];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetWidth() - Thickness));

					rChild.m_BasePosition = LayoutRect.GetLeft();
					ChildRect.SetRight(LayoutRect.GetLeft() + ClampedSize);
					SeparatorRect = LayoutRect;
					SeparatorRect.SetLeft(LayoutRect.GetLeft() + ClampedSize);
					SeparatorRect.SetRight(LayoutRect.GetLeft() + ClampedSize + Thickness);
					LayoutRect.TranslateLeft(ClampedSize + Thickness);
				}
				else
				{
					LayoutRect.TranslateLeft(DesiredSize[0]);
					ChildRect.SetRight(LayoutRect.GetLeft());
				}
				break;
			case DOCK_BOTTOM:
				DesiredSize = rChild.m_Widget->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), false, true);
				if (m_bResizable)
				{
					const int Size = rChild.m_OverrideSize >= 0 ? rChild.m_OverrideSize : DesiredSize[1];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetHeight() - Thickness));

					rChild.m_BasePosition = LayoutRect.GetBottom();
					ChildRect.SetTop(LayoutRect.GetBottom() - ClampedSize);
					SeparatorRect = LayoutRect;
					SeparatorRect.SetBottom(LayoutRect.GetBottom() - ClampedSize);
					SeparatorRect.SetTop(LayoutRect.GetBottom() - ClampedSize - Thickness);
					LayoutRect.TranslateBottom(-(ClampedSize + Thickness));
				}
				else
				{
					LayoutRect.TranslateBottom(-DesiredSize[1]);
					ChildRect.SetTop(LayoutRect.GetBottom());
				}
				break;
			case DOCK_RIGHT:
				DesiredSize = rChild.m_Widget->GetDesiredSize(pStyleSheet, pTextProcessor, ChildRect.GetDimensions(), true, false);
				if (m_bResizable)
				{
					const int Size = rChild.m_OverrideSize >= 0 ? rChild.m_OverrideSize : DesiredSize[0];
					const int ClampedSize = FClamp(Size, 0, FMax(0, LayoutRect.GetWidth() - Thickness));

					rChild.m_BasePosition = LayoutRect.GetRight();
					ChildRect.SetLeft(LayoutRect.GetRight() - ClampedSize);
					SeparatorRect = LayoutRect;
					SeparatorRect.SetRight(LayoutRect.GetRight() - ClampedSize);
					SeparatorRect.SetLeft(LayoutRect.GetRight() - ClampedSize - Thickness);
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

		if (m_bDockable && Dock != DOCK_FILL && m_DockHandleHeight > 0 && rChild.m_DockHandle)
		{
			FCanvasRect HandleRect = ChildRect;
			HandleRect.SetBottom(FMin(ChildRect.GetBottom(), ChildRect.GetTop() + m_DockHandleHeight));
			rChild.m_DragHandleRect = HandleRect;
			m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, rChild.m_DockHandle, HandleRect);
			ChildRect.TranslateTop(m_DockHandleHeight);
		}

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, rChild.m_Widget, ChildRect);

		// Arranged after the pane so it wins hit testing along the shared edge
		if (bHasDivider)
			m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, rChild.m_Divider, SeparatorRect);

		// If no space is left just return
		if (LayoutRect.GetWidth() == 0 || LayoutRect.GetHeight() == 0)
			return;
	}
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FDockLayout::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	if (m_bDockable && InputState.IsDown(F_INPUT_MOUSE_0))
	{
		const ivec2 MousePosition = InputState.GetMousePosition();
		const int nChildren = m_Children.GetNum();

		for (int i = 0; i < nChildren; i++)
		{
			if (m_Children[i].m_Dock == DOCK_FILL)
				continue;

			if (m_Children[i].m_DragHandleRect.Overlaps(MousePosition) && GetUserInterface()->LockFocus(GetThis()))
			{
				m_bDockDragArmed = true;
				m_iDockDragSource = i;
				m_DockDragStartPos = MousePosition;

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
	if (m_bDockDragArmed || m_bDockDragging)
	{
		if (m_bDockDragging && m_DockDragTargetZone != DOCK_UNASSIGNED)
			PerformReDock(m_iDockDragSource, m_DockDragTargetZone);

		m_bDockDragArmed = false;
		m_bDockDragging = false;
		m_iDockDragSource = -1;
		m_DockDragTargetZone = DOCK_UNASSIGNED;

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
	if (m_bDockDragArmed)
	{
		const ivec2 MousePosition = InputState.GetMousePosition();
		const ivec2 Delta = MousePosition - m_DockDragStartPos;
		const int AbsDeltaX = Delta.x < 0 ? -Delta.x : Delta.x;
		const int AbsDeltaY = Delta.y < 0 ? -Delta.y : Delta.y;

		const int DragDistance = GetUserInterface()->ScaleToDisplay(8);
		if (!m_bDockDragging && (AbsDeltaX > DragDistance || AbsDeltaY > DragDistance))
			m_bDockDragging = true;

		if (m_bDockDragging)
		{
			m_DockDragTargetZone = GetDockDropZone(MousePosition);
			GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_ALL);
			Repaint();
		}
	}
	else if (m_bDockable)
	{
		const ivec2 MousePosition = InputState.GetMousePosition();
		const int nChildren = m_Children.GetNum();

		for (int i = 0; i < nChildren; i++)
		{
			if (m_Children[i].m_Dock == DOCK_FILL)
				continue;

			if (m_DockHandleHeight > 0 && m_Children[i].m_DragHandleRect.Overlaps(MousePosition))
			{
				GetUserInterface()->RequestCursor(FSystemCursor::RESIZE_ALL);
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
	const FString ChildName = Properties.ReturnPropertyValue<FString>("Name", "");
	if (ChildName.IsEmpty())
		return;

	const LDock Dock = m_DockMap.ParseEnum<LDock>(ChildName, DOCK_ENUM_STRINGS, DOCK_UNASSIGNED);
	AddChild(Widget, Dock);

	if (Dock != DOCK_UNASSIGNED)
	{
		LChild& Child = m_Children[m_Children.GetNum() - 1];
		Child.m_Name = ChildName;
		Child.m_OverrideSize = m_SizeMap.ReturnPropertyValue<int>(ChildName, -1);
		Child.m_iOrder = m_OrderMap.ReturnPropertyValue<int>(ChildName, -1);
	}
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::GetChildren(FArray<FSharedPtr<FWidget>>& rArray) const
{
	const int nChildren = m_Children.GetNum();
	rArray.SetNum(nChildren);
	for (int i = 0; i < nChildren; i++)
		rArray[i] = m_Children[i].m_Widget;
}

// ----------------------------------------------------------------
// Function:	SaveUserSettings
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::SaveUserSettings(FPropertyMapStringKey& rSettings) const
{
	const int nChildren = m_Children.GetNum();

	FPropertyMapStringKey* pDockMap = new FPropertyMapStringKey;
	FPropertyMapStringKey* pSizeMap = new FPropertyMapStringKey;
	FPropertyMapStringKey* pOrderMap = new FPropertyMapStringKey;

	for (int i = 0; i < nChildren; i++)
	{
		const LChild& Child = m_Children[i];
		if (Child.m_Name.IsEmpty())
			continue;

		const char* pDockString = Child.m_Dock < DOCK_UNASSIGNED ? DOCK_ENUM_STRINGS[Child.m_Dock] : "";

		FProperty* pDockProperty = new FProperty;
		pDockProperty->SetValue(FString(pDockString));
		pDockMap->SetProperty(Child.m_Name, pDockProperty);

		FProperty* pSizeProperty = new FProperty;
		pSizeProperty->SetValue(Child.m_OverrideSize);
		pSizeMap->SetProperty(Child.m_Name, pSizeProperty);

		FProperty* pOrderProperty = new FProperty;
		pOrderProperty->SetValue(i);
		pOrderMap->SetProperty(Child.m_Name, pOrderProperty);
	}

	rSettings.SetMap("Dock", pDockMap);
	rSettings.SetMap("Size", pSizeMap);
	rSettings.SetMap("Order", pOrderMap);
}

// ----------------------------------------------------------------
// Function:	AddChild
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::AddChild(const FSharedPtr<FWidget>& m_Widget, LDock m_Dock)
{
	if (m_Dock == DOCK_UNASSIGNED)
		return;

	m_Widget->SetParent(this);

	LChild Child;
	Child.m_Widget = m_Widget;
	Child.m_Dock = m_Dock;

	if (m_bDockable && m_Dock != DOCK_FILL)
	{
		Child.m_DockHandle = FWidget::New(FString("FDockHandle"), GetUserInterface());
		Child.m_DockHandle->SetParent(this);
		FPropertyMapStringKey DefaultProps;
		Child.m_DockHandle->Setup(DefaultProps);
	}

	if (m_bResizable && m_Dock != DOCK_FILL)
	{
		// Axis is owned by Arrange, since re-docking changes it
		Child.m_Divider = FWidget::New<FDivider>(GetUserInterface());
		Child.m_Divider->SetParent(this);
	}

	m_Children.PushBack(Child);
}

// ----------------------------------------------------------------
// Function:	OnPostPaintChildren
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::OnPostPaintChildren(const FStyleSheet*, FCanvas* pCanvas, const FCanvasRect&, int /*PaintFlags*/) const
{
	if (m_bDockDragging && m_DockDragTargetZone != DOCK_UNASSIGNED)
		pCanvas->PaintRect(GetDockDropZoneRect(m_DockDragTargetZone), FColor32(64, 128, 255, 80));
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
// Function:	GetDockDropZone
// Description:	N/A
// ----------------------------------------------------------------
FDockLayout::LDock FDockLayout::GetDockDropZone(const ivec2& MousePosition) const
{
	const FCanvasRect Rect = m_Arranged.GetRect();
	if (!Rect.Overlaps(MousePosition))
		return DOCK_UNASSIGNED;

	const int W = Rect.GetWidth();
	const int H = Rect.GetHeight();
	const int X = MousePosition.x - Rect.GetLeft();
	const int Y = MousePosition.y - Rect.GetTop();
	const int ZoneW = W * 30 / 100;
	const int ZoneH = H * 30 / 100;

	if (X < ZoneW)
		return DOCK_LEFT;
	if (X >= W - ZoneW)
		return DOCK_RIGHT;
	if (Y < ZoneH)
		return DOCK_TOP;
	if (Y >= H - ZoneH)
		return DOCK_BOTTOM;

	return DOCK_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	GetDockDropZoneRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FDockLayout::GetDockDropZoneRect(LDock Zone) const
{
	FCanvasRect Rect = m_Arranged.GetRect();
	const int ZoneW = Rect.GetWidth() * 30 / 100;
	const int ZoneH = Rect.GetHeight() * 30 / 100;

	switch (Zone)
	{
		case DOCK_LEFT:
			Rect.SetRight(Rect.GetLeft() + ZoneW);
			break;
		case DOCK_RIGHT:
			Rect.SetLeft(Rect.GetRight() - ZoneW);
			break;
		case DOCK_TOP:
			Rect.SetBottom(Rect.GetTop() + ZoneH);
			break;
		case DOCK_BOTTOM:
			Rect.SetTop(Rect.GetBottom() - ZoneH);
			break;
		default:
			break;
	}

	return Rect;
}

// ----------------------------------------------------------------
// Function:	PerformReDock
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::PerformReDock(int iSource, LDock TargetDock)
{
	const LDock OldDock = m_Children[iSource].m_Dock;

	if (OldDock == TargetDock)
	{
		// Same-zone drop, promote one step earlier in processing order
		if (iSource > 0 && m_Children[iSource - 1].m_Dock != DOCK_FILL)
		{
			SwapChildren(iSource, iSource - 1);
			Rearrange();
		}
		return;
	}

	const FCanvasRect Rect = m_Arranged.GetRect();
	const int nChildren = m_Children.GetNum();

	const auto DefaultSize = [&](LDock m_Dock) -> int
	{
		return (m_Dock == DOCK_LEFT || m_Dock == DOCK_RIGHT) ? Rect.GetWidth() / 4 : Rect.GetHeight() / 4;
	};

	bool bSwapped = false;

	for (int i = 0; i < nChildren; i++)
	{
		if (i != iSource && m_Children[i].m_Dock == TargetDock)
		{
			m_Children[i].m_Dock = OldDock;
			m_Children[i].m_OverrideSize = DefaultSize(OldDock);
			m_Children[iSource].m_Dock = TargetDock;
			m_Children[iSource].m_OverrideSize = DefaultSize(TargetDock);

			bSwapped = true;
			break;
		}
	}

	if (!bSwapped)
	{
		m_Children[iSource].m_Dock = TargetDock;
		m_Children[iSource].m_OverrideSize = DefaultSize(TargetDock);
	}

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	SwapChildren
// Description:	N/A
// ----------------------------------------------------------------
void FDockLayout::SwapChildren(int iA, int iB)
{
	FSwap(m_Children[iA], m_Children[iB]);
}
