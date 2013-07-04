// ----------------------------------------------------------------
// File: ui_scrollbar.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/base/time/stepinfo.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_scrollbar.h"

const fp32 SCROLL_SPEED = 50.0f;
const fp32 SCROLL_DAMPING = 4.0f;
const fp32 SCROLL_DEADZONE = 0.5f;
const fp32 SCROLL_ELASTICITY = 1.5f;
const fp32 SCROLL_STICKINESS = 0.25f;

// ----------------------------------------------------------------
// Function:	FScrollBar
// Description: N/A
// ----------------------------------------------------------------
FScrollBar::FScrollBar()
{
	m_WindowHeight = 0;
	m_ContentHeight = 0;
	m_WindowPosition = 0;
	m_Speed = 0.0f;
	m_Error = 0.0f;
	m_Sensitivity = 3;
	m_bDraggingThumb = false;
	m_ThumbClickOffset = 0;

	m_Flags.Add(FLAG_UPDATE);
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FScrollBar::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetValue("SENSITIVITY", m_Sensitivity);
	Properties.GetValue("WINDOWHEIGHT", m_WindowHeight);
	Properties.GetValue("CONTENTHEIGHT", m_ContentHeight);
	Properties.GetValue("THUMBPOSITION", m_WindowPosition);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnUpdate
// Description: N/A
// ----------------------------------------------------------------
void FScrollBar::OnUpdate(const FArrangedWidget& ArrangedWidget, const FStepInfo& StepInfo)
{
	if (m_Speed != 0.0f || m_Error != 0.0f)
	{
		const fp32 dt = StepInfo.GetDeltaTime();

		// Compute how much to move the window
		const fp32 WindowOffset = SCROLL_SPEED * dt * m_Speed;
		const int WindowOffsetInt = FMath::RoundInt(WindowOffset + m_Error);

		// Update error
		m_Error += WindowOffset - WindowOffsetInt;

		// Set new position
		SetWindowPosition(m_WindowPosition + WindowOffsetInt);

		// Damping
		m_Speed -= m_Speed * FMin(1.0f, dt * SCROLL_DAMPING);

		// Deadzone
		if (FMath::Abs(m_Speed) < SCROLL_DEADZONE)
			StopScrolling();
	}
}

// ----------------------------------------------------------------
// Function:	OnMouseWheel
// Description: N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta)
{
	Scroll(fp32(-Delta));
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseMove(const FArrangedWidget& ArrangedWidget, const FInputState& InputState)
{
	if (m_bDraggingThumb)
	{
		const FCanvasRect& ArrangedRect = ArrangedWidget.GetRect();
		const ivec2 MousePosition = InputState.GetMousePosition();
		const ivec2 LocalMousePosition = ArrangedWidget.GetLocalPosition(MousePosition);

		int WindowPosition = m_ContentHeight * (LocalMousePosition[1] - m_ThumbClickOffset) / ArrangedRect.GetDimensions()[1];

		SetWindowPosition(WindowPosition);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		F_ASSERT(m_bDraggingThumb == false);

		const FCanvasRect& ArrangedRect = ArrangedWidget.GetRect();
		const FCanvasRect ThumbRect = GetThumbRect(ArrangedRect);
		const ivec2 MousePosition = InputState.GetMousePosition();
		const ivec2 LocalMousePosition = ArrangedWidget.GetLocalPosition(MousePosition);
		const int ScrollableHeight = m_ContentHeight - m_WindowHeight;

		int ScrollDirection = 1;

		if (ThumbRect.Overlaps(MousePosition))
		{
			// Clicking inside thumb
			m_bDraggingThumb = true;
			m_ThumbClickOffset = MousePosition[ScrollDirection] - ThumbRect.GetTopLeftPosition()[ScrollDirection];

			StopScrolling();

			ArrangedWidget.GetUserInterface()->LockFocus(GetThis());
		}
		else if (MousePosition[ScrollDirection] < ThumbRect.GetTopLeftPosition()[ScrollDirection])
		{
			// Clicking above thumb
			Scroll(-5);
		}
		else
		{
			// Clicking below thumb
			Scroll(5);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description: N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseRelease(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		m_bDraggingThumb = false;
		ArrangedWidget.GetUserInterface()->UnlockFocus(GetThis());
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description: N/A
// ----------------------------------------------------------------
void FScrollBar::OnMouseLeave(const FArrangedWidget&, const FInputState&)
{
	m_bDraggingThumb = false;
}

// ----------------------------------------------------------------
// Function:	Scroll
// Description: N/A
// ----------------------------------------------------------------
void FScrollBar::Scroll(fp32 Amount)
{
	// Only scroll if there are something to scroll
	if (Amount == 0 || m_ContentHeight <= m_WindowHeight)
		return;
	if (Amount < 0 && m_WindowPosition <= 0)
		return;
	if (Amount > 0 && m_WindowPosition >= m_ContentHeight - m_WindowHeight)
		return;

	const fp32 Acceleration = Amount * m_Sensitivity;

	if (FMath::Abs(m_Speed) < SCROLL_DEADZONE || FMath::Sign(m_Speed) == FMath::Sign(Acceleration))
		m_Speed += Acceleration;
	else
		m_Speed *= 0.1f;
}

// ----------------------------------------------------------------
// Function:	SetWindowPosition
// Description: N/A
// ----------------------------------------------------------------
void FScrollBar::SetWindowPosition(int WindowPosition)
{
	m_WindowPosition = FClamp(WindowPosition, 0, FMax(0, m_ContentHeight - m_WindowHeight));

	//ArrangedWidget.InvalidateRect();
}

// ----------------------------------------------------------------
// Function:	SetContentHeight
// Description: N/A
// ----------------------------------------------------------------
void FScrollBar::SetContentHeight(int WindowHeight, int ContentHeight)
{
	bool bWindowAtEnd = m_WindowPosition == m_ContentHeight - m_WindowHeight;

	m_WindowHeight = WindowHeight;
	m_ContentHeight = ContentHeight;

	// If the window is at the end, keep it that way
	if (bWindowAtEnd)
		m_WindowPosition = FMax(0, ContentHeight - m_WindowHeight);
	else
		m_WindowPosition = FClamp(m_WindowPosition, 0, FMax(0, ContentHeight - m_WindowHeight));
}		

// ----------------------------------------------------------------
// Function:	GetWindowPosition
// Description: N/A
// ----------------------------------------------------------------
int FScrollBar::GetWindowPosition() const
{
	return FMath::RoundInt(m_WindowPosition + m_Speed*SCROLL_ELASTICITY);
}

// ----------------------------------------------------------------
// Function:	StopScrolling
// Description: N/A
// ----------------------------------------------------------------
void FScrollBar::StopScrolling()
{
	m_Speed = 0.0f;
	m_Error = 0.0f;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FScrollBarVertical);

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FScrollBarVertical::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	FCanvasRect ThumbRect = GetThumbRect(Rect);

	if (m_Speed > SCROLL_DEADZONE)
		ThumbRect.MoveTopEdge(FMath::RoundInt(m_Speed*-SCROLL_STICKINESS));
	else if (m_Speed < -SCROLL_DEADZONE) 
		ThumbRect.MoveBottomEdge(FMath::RoundInt(m_Speed*-SCROLL_STICKINESS));

	pStyleSheet->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.BACKGROUND", Rect);
	pStyleSheet->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.THUMB", ThumbRect);

	if (m_ContentHeight > m_WindowHeight)
		pStyleSheet->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.THUMB.USABLE", ThumbRect);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FScrollBarVertical::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const FUIBrush& Brush = pStyleSheet->FindBrush("SCROLLBAR.VERTICAL.BACKGROUND");
	return ivec2(Brush.m_TextureRect.GetWidth(), LayoutSize.y);
}

// ----------------------------------------------------------------
// Function:	GetThumbRect
// Description: N/A
// ----------------------------------------------------------------
FCanvasRect FScrollBarVertical::GetThumbRect(const FCanvasRect &Rect) const
{
	int ThumbHeight = Rect.GetHeight();
	int ThumbPosition = 0;

	if (m_ContentHeight > m_WindowHeight)
	{
		ThumbHeight = FMax(Rect.GetHeight() * m_WindowHeight / m_ContentHeight, 16);
		ThumbPosition = (Rect.GetHeight() - ThumbHeight) * m_WindowPosition / (m_ContentHeight - m_WindowHeight);
	}

	FCanvasRect ThumbRect = FCanvasRect::SizeConstruct(ivec2(Rect.GetWidth(), ThumbHeight));
	ThumbRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, ThumbPosition);

	return ThumbRect;
}
