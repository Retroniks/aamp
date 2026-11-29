// ----------------------------------------------------------------
// File: ui_divider.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/app/cursor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_divider.h"

F_CLASS_REGISTER(FDivider);

// ----------------------------------------------------------------
// Function:	FDivider
// Description:	N/A
// ----------------------------------------------------------------
FDivider::FDivider(LAxis Axis)
	: m_Axis(Axis)
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::Construct()
{
	LSuperClass::Construct();

	ApplyAxisStyles();
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	if (m_bOpaque)
	{
		const FStyle& BackgroundStyle = pStyleSheet->FindStyle("FDivider.Background");
		if (BackgroundStyle.m_BrushName.IsValidKey())
			pStyleSheet->PaintBrush(pCanvas, BackgroundStyle.m_BrushName, Rect);
	}

	const FStyle& Style = GetStyle(pStyleSheet);
	const FHashKey& Brush = m_bDragging && m_BrushDragging.IsValidKey() ? m_BrushDragging : Style.m_BrushName;
	if (Brush.IsValidKey())
		pStyleSheet->PaintBrush(pCanvas, Brush, GetContentRect(pStyleSheet, Rect));
}

// ----------------------------------------------------------------
// Function:	OnHitTest
// Description:	N/A
// ----------------------------------------------------------------
bool FDivider::OnHitTest(const ivec2& Position) const
{
	if (!m_bInteractive)
		return false;

	return GetArranged().GetRect().Overlaps(Position);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FDivider::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button != F_INPUT_MOUSE_0 || !m_bInteractive)
		return false;

	if (GetUserInterface()->LockFocus(GetThis()))
	{
		m_bDragging = true;
		m_DragCoordinate = GetAxisCoordinate(InputState.GetMousePosition());
		m_GrabOffset = m_DragCoordinate - GetAxisOrigin(GetArranged().GetRect());

		Repaint();

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FDivider::OnMouseRelease(const FInputState&, int /*Button*/)
{
	if (!m_bDragging)
		return false;

	m_bDragging = false;

	Repaint();
	GetUserInterface()->UnlockFocus(GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FDivider::OnMouseMove(const FInputState& InputState)
{
	if (m_bDragging || m_bInteractive)
		GetUserInterface()->RequestCursor(m_Axis == AXIS_VERTICAL ? FSystemCursor::RESIZE_NS : FSystemCursor::RESIZE_EW);

	if (m_bDragging)
	{
		const int Coordinate = GetAxisCoordinate(InputState.GetMousePosition());

		if (Coordinate != m_DragCoordinate)
		{
			m_DragCoordinate = Coordinate;
			Rearrange();
		}

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetAxis
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::SetAxis(LAxis Axis)
{
	// Safe to early-out on the first call, since Construct has already applied the styles
	if (Axis == m_Axis)
		return;

	m_Axis = Axis;

	ApplyAxisStyles();
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::Reset()
{
	// Only release the lock when this divider is the one holding it
	if (m_bDragging)
	{
		m_bDragging = false;
		GetUserInterface()->UnlockFocus(GetThis());
	}

	Repaint();
}

// ----------------------------------------------------------------
// Function:	GetDragCoordinate
// Description:	N/A
// ----------------------------------------------------------------
int FDivider::GetDragCoordinate(const FStyleSheet* pStyleSheet) const
{
	const FCanvasRect& StripRect = GetArranged().GetRect();
	const int MarginLead = GetAxisOrigin(StripRect) - GetAxisOrigin(StripRect + GetMargin(pStyleSheet));

	return m_DragCoordinate - m_GrabOffset - MarginLead;
}

// ----------------------------------------------------------------
// Function:	GetThickness
// Description:	N/A
// ----------------------------------------------------------------
int FDivider::GetThickness(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const int BrushThickness = GetBrushThickness(pStyleSheet);
	ivec2 Size(BrushThickness, BrushThickness);

	// m_Border is left out since its purpose is forgotten and the implementation is lacking
	Size += Style.m_Padding;
	Size += Style.m_Margin;

	return m_Axis == AXIS_VERTICAL ? Size.y : Size.x;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FDivider::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& LayoutSize) const
{
	const int Thickness = GetBrushThickness(pStyleSheet);

	return m_Axis == AXIS_VERTICAL ? ivec2(LayoutSize.x, Thickness) : ivec2(Thickness, LayoutSize.y);
}

// ----------------------------------------------------------------
// Function:	GetBrushThickness
// Description:	N/A
// ----------------------------------------------------------------
int FDivider::GetBrushThickness(const FStyleSheet* pStyleSheet) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FStyleBrush& Brush = pStyleSheet->FindBrush(Style.m_BrushName);
	const int Thickness = m_Axis == AXIS_VERTICAL ? Brush.GetHeight() : Brush.GetWidth();

	return Thickness > 0 ? FMax(1, Thickness) : 0;
}

// ----------------------------------------------------------------
// Function:	ApplyAxisStyles
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::ApplyAxisStyles()
{
	if (m_Axis == AXIS_VERTICAL)
	{
		SetStyle("FDivider.Vertical");
		m_BrushDragging = "Divider.Vertical.Dragging";
	}
	else
	{
		SetStyle("FDivider.Horizontal");
		m_BrushDragging = "Divider.Horizontal.Dragging";
	}
}
