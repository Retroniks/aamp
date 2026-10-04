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
	// The base class assigns the style from the class name, so the axis styles have to be applied after it
	LSuperClass::Construct();

	ApplyAxisStyles();
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	if (m_bOpaque)
	{
		const FStyle& BackgroundStyle = pStyleSheet->FindStyle("FDIVIDER.BACKGROUND");
		if (BackgroundStyle.m_BrushName.IsValidKey())
			pStyleSheet->PaintBrush(pCanvas, BackgroundStyle.m_BrushName, Rect);
	}

	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);
}

// ----------------------------------------------------------------
// Function:	GetStyle
// Description:	N/A
// ----------------------------------------------------------------
const FStyle& FDivider::GetStyle(const FStyleSheet* pStyleSheet) const
{
	if (m_bDragging)
		return m_CachedStyle.Get(pStyleSheet, m_DraggingStyleName);
	else if (m_bHovered)
		return m_CachedStyle.Get(pStyleSheet, m_HoveredStyleName);
	else
		return m_CachedStyle.Get(pStyleSheet, m_DefaultStyleName);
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

			// The owning layout reads the coordinate back while arranging
			Rearrange();
		}

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseEnter
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::OnMouseEnter(const FInputState&)
{
	m_bHovered = true;

	Repaint();
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::OnMouseLeave(const FInputState&)
{
	m_bHovered = false;

	Repaint();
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

	m_bHovered = false;

	Repaint();
}

// ----------------------------------------------------------------
// Function:	GetThickness
// Description:	N/A
// ----------------------------------------------------------------
int FDivider::GetThickness(const FStyleSheet* pStyleSheet) const
{
	// Deliberately the base style and not GetStyle, so hover and drag never move layout geometry
	const FStyle& Style = pStyleSheet->FindStyle(m_DefaultStyleName);
	const FStyleBrush& Brush = pStyleSheet->FindBrush(Style.m_BrushName);
	const int Thickness = m_Axis == AXIS_VERTICAL ? Brush.GetHeight() : Brush.GetWidth();

	return Thickness > 0 ? FMax(1, Thickness) : 0;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FDivider::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& LayoutSize) const
{
	const int Thickness = GetThickness(pStyleSheet);

	return m_Axis == AXIS_VERTICAL ? ivec2(LayoutSize.x, Thickness) : ivec2(Thickness, LayoutSize.y);
}

// ----------------------------------------------------------------
// Function:	ApplyAxisStyles
// Description:	N/A
// ----------------------------------------------------------------
void FDivider::ApplyAxisStyles()
{
	// The axis is named for the direction of motion, the brushes for the orientation of the strip
	if (m_Axis == AXIS_VERTICAL)
	{
		SetStyle("FDIVIDER.HORIZONTAL");
		m_HoveredStyleName = "FDIVIDER.HORIZONTAL:HOVERED";
		m_DraggingStyleName = "FDIVIDER.HORIZONTAL:DRAGGING";
	}
	else
	{
		SetStyle("FDIVIDER.VERTICAL");
		m_HoveredStyleName = "FDIVIDER.VERTICAL:HOVERED";
		m_DraggingStyleName = "FDIVIDER.VERTICAL:DRAGGING";
	}
}
