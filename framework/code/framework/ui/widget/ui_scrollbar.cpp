// ----------------------------------------------------------------
// File: ui_scrollbar.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/base/time/stepinfo.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_scrollbar.h"

static constexpr float32 SCROLL_SPEED = 50.0f;
static constexpr float32 SCROLL_DAMPING = 4.0f;
static constexpr float32 SCROLL_DEADZONE = 0.5f;
static constexpr float32 SCROLL_ELASTICITY = 1.5f;
static constexpr float32 SCROLL_STICKINESS = 0.5f;

// ----------------------------------------------------------------
// Function:	FScrollBar
// Description:	N/A
// ----------------------------------------------------------------
FScrollBar::FScrollBar()
{
	m_Speed = 0.0f;
	m_Error = 0.0f;
	m_Sensitivity = 5.0f;
	m_WindowHeight = 0;
	m_ContentHeight = 0;
	m_WindowPosition = 0;
	m_bDraggingThumb = false;
	m_ThumbClickOffset = 0;

	m_Flags.Add(FLAG_UPDATE);
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	Properties.GetPropertyValue("SENSITIVITY", m_Sensitivity);
	Properties.GetPropertyValue("WINDOWHEIGHT", m_WindowHeight);
	Properties.GetPropertyValue("CONTENTHEIGHT", m_ContentHeight);
	Properties.GetPropertyValue("THUMBPOSITION", m_WindowPosition);

	return true;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::Update(const FStepInfo& StepInfo)
{
	if (m_Speed != 0.0f || m_Error != 0.0f)
	{
		const float32 dt = StepInfo.GetDeltaTime32();

		// Compute how much to move the window
		const float32 WindowOffset = SCROLL_SPEED * dt * m_Speed;
		const int WindowOffsetInt = FMath::RoundToInt32(WindowOffset + m_Error);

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
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseWheel(const FInputState&, int Delta)
{
	Scroll(float32(-Delta));
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseMove(const FInputState& InputState)
{
	if (m_bDraggingThumb)
	{
		const FArrangedWidget& ArrangedWidget = GetArranged();
		const FCanvasRect& ArrangedRect = ArrangedWidget.GetRect();
		const ivec2 MousePosition = InputState.GetMousePosition();
		const ivec2 LocalMousePosition = ArrangedWidget.GetLocalPosition(MousePosition);

		if (ArrangedRect.GetHeight() > 0)
		{
			const int64 ContentHeight = m_ContentHeight;
			const int64 ThumbTop = LocalMousePosition[1] - m_ThumbClickOffset;
			const int WindowPosition = int(ContentHeight * ThumbTop / ArrangedRect.GetHeight());
			SetWindowPosition(WindowPosition);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		F_ASSERT(m_bDraggingThumb == false);

		const FCanvasRect& ArrangedRect = GetArranged().GetRect();
		const FCanvasRect ThumbRect = GetThumbRect(ArrangedRect);
		const ivec2 MousePosition = InputState.GetMousePosition();

		int ScrollDirection = 1;

		if (ThumbRect.Overlaps(MousePosition))
		{
			// Clicking inside thumb
			if (GetUserInterface()->LockFocus(GetThis()))
			{
				m_bDraggingThumb = true;
				m_ThumbClickOffset = MousePosition[ScrollDirection] - ThumbRect.GetTopLeftPosition()[ScrollDirection];

				StopScrolling();
			}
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
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && m_bDraggingThumb)
	{
		m_bDraggingThumb = false;
		GetUserInterface()->UnlockFocus(GetThis());
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::OnMouseLeave(const FInputState&)
{
	m_bDraggingThumb = false;
}

// ----------------------------------------------------------------
// Function:	Scroll
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::Scroll(float32 Amount)
{
	// Only scroll if there are something to scroll
	if (Amount == 0 || m_ContentHeight <= m_WindowHeight)
		return;
	if (Amount < 0 && m_WindowPosition <= 0)
		return;
	if (Amount > 0 && m_WindowPosition >= m_ContentHeight - m_WindowHeight)
		return;

	const float32 Acceleration = Amount * m_Sensitivity;

	if (FMath::Abs(m_Speed) < SCROLL_DEADZONE || FMath::Sign(m_Speed) == FMath::Sign(Acceleration))
		m_Speed += Acceleration;
	else
		m_Speed *= 0.1f;

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	SetWindowPosition
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::SetWindowPosition(int WindowPosition)
{
	m_WindowPosition = FClamp(WindowPosition, 0, FMax(0, m_ContentHeight - m_WindowHeight));

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	SetContentHeight
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::SetContentHeight(int WindowHeight, int ContentHeight, bool bKeepWindowAtEnd)
{
	if (WindowHeight != m_WindowHeight || ContentHeight != m_ContentHeight)
	{
		const bool bWindowAtEnd = bKeepWindowAtEnd && m_WindowPosition >= m_ContentHeight - m_WindowHeight;

		m_WindowHeight = WindowHeight;
		m_ContentHeight = ContentHeight;

		if (bWindowAtEnd)
			m_WindowPosition = FMax(0, ContentHeight - WindowHeight);
		else
			m_WindowPosition = FClamp(m_WindowPosition, 0, FMax(0, ContentHeight - WindowHeight));

		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	GetWindowPosition
// Description:	N/A
// ----------------------------------------------------------------
int FScrollBar::GetWindowPosition() const
{
	return FMath::RoundToInt32(m_WindowPosition + m_Speed*SCROLL_ELASTICITY);
}

// ----------------------------------------------------------------
// Function:	StopScrolling
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::StopScrolling()
{
	m_Speed = 0.0f;
	m_Error = 0.0f;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FScrollBarVertical);

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBarVertical::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	FCanvasRect ThumbRect = GetThumbRect(Rect);

	if (m_Speed > SCROLL_DEADZONE)
		ThumbRect.TranslateTop(FMath::RoundToInt32(m_Speed*-SCROLL_STICKINESS));
	else if (m_Speed < -SCROLL_DEADZONE)
		ThumbRect.TranslateBottom(FMath::RoundToInt32(m_Speed*-SCROLL_STICKINESS));

	pStyleSheet->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.BACKGROUND", Rect);
	pStyleSheet->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.THUMB", ThumbRect);

	if (m_ContentHeight > m_WindowHeight)
		pStyleSheet->PaintBrush(pCanvas, "SCROLLBAR.VERTICAL.THUMB.USABLE", ThumbRect);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FScrollBarVertical::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& LayoutSize) const
{
	const FStyleBrush& Brush = pStyleSheet->FindBrush("SCROLLBAR.VERTICAL.BACKGROUND");
	return ivec2(Brush.GetWidth(), LayoutSize.y);
}

// ----------------------------------------------------------------
// Function:	GetThumbRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FScrollBarVertical::GetThumbRect(const FCanvasRect &Rect) const
{
	int ThumbHeight = Rect.GetHeight();
	int ThumbPosition = 0;

	if (m_ContentHeight > m_WindowHeight)
	{
		const int64 TrackHeight = Rect.GetHeight();
		ThumbHeight = FMax(int(TrackHeight * m_WindowHeight / m_ContentHeight), 24);

		const int64 ThumbTravel = Rect.GetHeight() - ThumbHeight;
		ThumbPosition = int(ThumbTravel * m_WindowPosition / (m_ContentHeight - m_WindowHeight));
	}

	FCanvasRect ThumbRect = FCanvasRect::SizeConstruct(ivec2(Rect.GetWidth(), ThumbHeight));
	ThumbRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, ThumbPosition);

	return ThumbRect;
}
