// ----------------------------------------------------------------
// File: ui_scrollbar.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/base/time/stepinfo.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_button.h>
#include "ui_scrollbar.h"

constexpr float32 SCROLL_SPEED = 50.0f;
constexpr float32 SCROLL_DAMPING = 4.0f;
constexpr float32 SCROLL_DEADZONE = 0.5f;
constexpr float32 SCROLL_ELASTICITY = 1.5f;
constexpr float32 SCROLL_STICKINESS = 0.5f;

constexpr FDuration SCROLL_ARROW_REPEAT_DELAY = FDuration::FromMillisecondsI64(300);
constexpr FDuration SCROLL_ARROW_REPEAT_INTERVAL = FDuration::FromMillisecondsI64(50);

// Up, pressed and disabled brushes of the up and down arrow buttons
constexpr FHashKey SCROLL_VERTICAL_ARROW_BRUSHES[2][3] = {
	{ "ScrollBar.Vertical.Up", "ScrollBar.Vertical.Up.Pressed", "ScrollBar.Vertical.Up.Disabled" },
	{ "ScrollBar.Vertical.Down", "ScrollBar.Vertical.Down.Pressed", "ScrollBar.Vertical.Down.Disabled" }
};

// ----------------------------------------------------------------
// Function:	GetArrowDirection
// Description:	Returns -1 for a back arrow button and 1 for a forward arrow button
// ----------------------------------------------------------------
static int GetArrowDirection(int iArrow)
{
	return iArrow % 2 == 0 ? -1 : 1;
}

// ----------------------------------------------------------------
// Function:	GetAxisSlice
// Description:	Returns the part of the rectangle that starts at Start with Length along the axis
// ----------------------------------------------------------------
static FCanvasRect GetAxisSlice(const FCanvasRect& Rect, int Axis, int Start, int Length)
{
	ivec2 Min = Rect.GetTopLeftPosition();
	ivec2 Max = Rect.GetBottomRightPosition();
	Min[Axis] = Start;
	Max[Axis] = Start + Length;

	return FCanvasRect::PositionConstruct(Min, Max);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FScrollBar
// Description:	N/A
// ----------------------------------------------------------------
FScrollBar::FScrollBar()
{
	m_Flags.Add(FLAG_UPDATE);
}

// ----------------------------------------------------------------
// Function:	~FScrollBar
// Description:	Defined here where FButton is complete
// ----------------------------------------------------------------
FScrollBar::~FScrollBar() = default;

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::Construct()
{
	LSuperClass::Construct();

	for (int i = 0; i < 4; i++)
	{
		const FHashKey* aBrushes = GetArrowBrushes()[i % 2];

		FSharedPtr<FButton> Button = New<FButton>();
		Button->SetStyle(FHashKey());
		Button->SetPressEvent("OnPressScrollArrow");
		Button->SetBrushes(aBrushes[0], aBrushes[1], aBrushes[2]);
		m_aArrowButtons[i] = Button;
	}

	m_EventHandler.Register("OnPressScrollArrow", FDelegateFactory::Create<&LThisClass::Event_PressArrow>(this));
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	Properties.GetPropertyValue("Sensitivity", m_Sensitivity);
	Properties.GetPropertyValue("WindowHeight", m_WindowHeight);
	Properties.GetPropertyValue("ContentHeight", m_ContentHeight);
	Properties.GetPropertyValue("ThumbPosition", m_WindowPosition);

	return true;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::Update(const FStepInfo& StepInfo)
{
	UpdateArrowButtons();

	if (m_iHeldArrow >= 0)
	{
		m_RepeatTime -= StepInfo.GetDeltaTime();

		// Repeat at most once per update and skip missed repeats
		if (m_RepeatTime <= FDuration())
		{
			Scroll(float32(GetArrowDirection(m_iHeldArrow)));
			m_RepeatTime = SCROLL_ARROW_REPEAT_INTERVAL + m_RepeatTime % SCROLL_ARROW_REPEAT_INTERVAL;
		}
	}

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
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const FCanvasRect& Rect = m_Arranged.GetRect();
	const int Axis = GetScrollAxis();
	const int Start = Rect.GetTopLeftPosition()[Axis];
	const int End = Rect.GetBottomRightPosition()[Axis];
	int ArrowLength = 0;
	const int nEndArrows = GetNumEndArrows(Rect, ArrowLength);

	// The start takes the first arrows from its edge and the end the last arrows up to its edge
	for (int i = 0; i < nEndArrows; i++)
	{
		const FCanvasRect StartRect = GetAxisSlice(Rect, Axis, Start + i * ArrowLength, ArrowLength);
		const FCanvasRect EndRect = GetAxisSlice(Rect, Axis, End - (nEndArrows - i) * ArrowLength, ArrowLength);

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_aArrowButtons[i], StartRect);
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_aArrowButtons[4 - nEndArrows + i], EndRect);
	}

	if (m_iHeldArrow >= 0 && !m_Arranged.FindChild(m_aArrowButtons[m_iHeldArrow]))
		StopArrowRepeat();
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	Arrow buttons are children even when they are not arranged
// ----------------------------------------------------------------
void FScrollBar::GetChildren(FArray<FSharedPtr<FWidget>>& rArray) const
{
	rArray.Clear();

	for (const FSharedPtr<FButton>& Button : m_aArrowButtons)
		rArray.PushBack(Button);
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
		const int Axis = GetScrollAxis();
		const FCanvasRect TrackRect = GetTrackRect(GetArranged().GetRect());
		const int Travel = TrackRect.GetDimensions()[Axis] - GetThumbRect(TrackRect).GetDimensions()[Axis];

		if (Travel > 0)
		{
			const int64 ThumbStart = int64(InputState.GetMousePosition()[Axis]) - TrackRect.GetTopLeftPosition()[Axis] - m_ThumbClickOffset;
			const int64 Position = FClamp<int64>(ThumbStart, 0, Travel) * FMax(0, m_ContentHeight - m_WindowHeight) / Travel;
			SetWindowPosition(int(Position));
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
	const FCanvasRect TrackRect = GetTrackRect(GetArranged().GetRect());
	const ivec2 MousePosition = InputState.GetMousePosition();

	// A click on a disabled arrow button bubbles up here and must not page the track
	if (Button == F_INPUT_MOUSE_0 && TrackRect.Overlaps(MousePosition))
	{
		F_ASSERT(m_bDraggingThumb == false);

		const FCanvasRect ThumbRect = GetThumbRect(TrackRect);
		const int Axis = GetScrollAxis();

		if (ThumbRect.Overlaps(MousePosition))
		{
			// Clicking inside thumb
			if (GetUserInterface()->LockFocus(GetThis()))
			{
				m_bDraggingThumb = true;
				m_ThumbClickOffset = MousePosition[Axis] - ThumbRect.GetTopLeftPosition()[Axis];

				StopScrolling();
			}
		}
		else if (MousePosition[Axis] < ThumbRect.GetTopLeftPosition()[Axis])
		{
			// Clicking before thumb
			Scroll(-5);
		}
		else
		{
			// Clicking after thumb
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
	if (Button == F_INPUT_MOUSE_0)
		StopInteraction();

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::OnMouseLeave(const FInputState&)
{
	StopInteraction();
}

// ----------------------------------------------------------------
// Function:	OnFocusLost
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget)
{
	StopInteraction();
	LSuperClass::OnFocusLost(FocusedWidget);
}

// ----------------------------------------------------------------
// Function:	OnRemoved
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::OnRemoved()
{
	StopInteraction();
	LSuperClass::OnRemoved();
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
// Function:	SetWindowPosition
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::SetWindowPosition(int WindowPosition)
{
	m_WindowPosition = FClamp(WindowPosition, 0, FMax(0, m_ContentHeight - m_WindowHeight));

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	GetWindowPosition
// Description:	N/A
// ----------------------------------------------------------------
int FScrollBar::GetWindowPosition() const
{
	const FStyleSheet* pStyleSheet = GetUserInterface()->GetStyleSheet();
	const bool bElasticity = GetWidgetProperties(pStyleSheet).ReturnPropertyValue<bool>("bElasticity", true);
	const float32 Offset = bElasticity ? m_Speed * SCROLL_ELASTICITY : 0.0f;

	return FMath::RoundToInt32(m_WindowPosition + Offset);
}

// ----------------------------------------------------------------
// Function:	CanScrollArrow
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::CanScrollArrow(int Direction) const
{
	return !IsDisabled() && m_ContentHeight > m_WindowHeight && (Direction < 0 ? m_WindowPosition > 0 : m_WindowPosition < m_ContentHeight - m_WindowHeight);
}

// ----------------------------------------------------------------
// Function:	StopInteraction
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::StopInteraction()
{
	StopArrowRepeat();

	// Only a thumb drag locks the focus
	if (m_bDraggingThumb)
	{
		m_bDraggingThumb = false;
		GetUserInterface()->UnlockFocus(GetThis());
	}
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

// ----------------------------------------------------------------
// Function:	UpdateArrowButtons
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::UpdateArrowButtons()
{
	// The hold ends when its button is released, left, loses focus, is no longer arranged or reaches the end
	if (m_iHeldArrow >= 0)
	{
		const FButton* pButton = m_aArrowButtons[m_iHeldArrow];
		const bool bArmed = pButton->GetStatus() == FButton::LStatus::DOWN && GetUserInterface()->GetFocusedWidget().GetPtr() == pButton && GetArranged().FindChild(pButton) && CanScrollArrow(GetArrowDirection(m_iHeldArrow));

		if (!bArmed)
			StopArrowRepeat();
	}

	for (int i = 0; i < 4; i++)
	{
		FButton* pButton = m_aArrowButtons[i];

		// A button is only down while it holds its arrow, so a canceled hold can't be armed again
		if (m_iHeldArrow != i)
			pButton->SetStatus(FButton::LStatus::UP);

		pButton->SetDisabled(!CanScrollArrow(GetArrowDirection(i)));
	}
}

// ----------------------------------------------------------------
// Function:	StopArrowRepeat
// Description:	N/A
// ----------------------------------------------------------------
void FScrollBar::StopArrowRepeat()
{
	if (m_iHeldArrow >= 0)
	{
		m_aArrowButtons[m_iHeldArrow]->SetStatus(FButton::LStatus::UP);
		m_iHeldArrow = -1;
	}
}

// ----------------------------------------------------------------
// Function:	GetTrackRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FScrollBar::GetTrackRect(const FCanvasRect& Rect) const
{
	const int Axis = GetScrollAxis();
	int ArrowLength = 0;
	const int nEndArrows = GetNumEndArrows(Rect, ArrowLength);
	const int EndLength = nEndArrows * ArrowLength;

	ivec2 Min = Rect.GetTopLeftPosition();
	ivec2 Max = Rect.GetBottomRightPosition();
	Min[Axis] += EndLength;
	Max[Axis] -= EndLength;

	return FCanvasRect::PositionConstruct(Min, Max);
}

// ----------------------------------------------------------------
// Function:	GetNumEndArrows
// Description:	Double arrows fall back to single arrows when only these fit
// ----------------------------------------------------------------
int FScrollBar::GetNumEndArrows(const FCanvasRect& Rect, int& rArrowLength) const
{
	const FStyleSheet* pStyleSheet = GetUserInterface()->GetStyleSheet();
	const FPropertyMapHashKey& Properties = GetWidgetProperties(pStyleSheet);

	int nEndArrows = 0;
	rArrowLength = 0;

	if (Properties.ReturnPropertyValue<bool>("bArrowButtons", false))
	{
		const int Axis = GetScrollAxis();
		const FStyleBrush& Brush = pStyleSheet->FindBrush(GetArrowBrushes()[0][0]);
		rArrowLength = ivec2(Brush.GetWidth(), Brush.GetHeight())[Axis];

		// Keep at least one pixel of track
		if (rArrowLength > 0)
		{
			const int nMaxEndArrows = Properties.ReturnPropertyValue<bool>("bDoubleArrowButtons", false) ? 2 : 1;
			nEndArrows = FMin(nMaxEndArrows, (Rect.GetDimensions()[Axis] - 1) / 2 / rArrowLength);
		}
	}

	return nEndArrows;
}

// ----------------------------------------------------------------
// Function:	Event_PressArrow
// Description:	N/A
// ----------------------------------------------------------------
bool FScrollBar::Event_PressArrow(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FWidgetEvent_Click> ClickEvent = Event;
	const FWidget* pSource = Event->GetSource().GetPtr();

	int iArrow = -1;
	for (int i = 0; i < 4; i++)
	{
		if (pSource == m_aArrowButtons[i].GetPtr())
			iArrow = i;
	}

	if (iArrow >= 0 && ClickEvent->GetButton() == F_INPUT_MOUSE_0 && GetArranged().FindChild(pSource) && CanScrollArrow(GetArrowDirection(iArrow)))
	{
		if (m_iHeldArrow != iArrow)
			StopArrowRepeat();

		m_iHeldArrow = iArrow;
		m_RepeatTime = SCROLL_ARROW_REPEAT_DELAY;
		Scroll(float32(GetArrowDirection(iArrow)));
	}

	return true;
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

	const FCanvasRect TrackRect = GetTrackRect(Rect);
	FCanvasRect ThumbRect = GetThumbRect(TrackRect);

	if (GetWidgetProperties(pStyleSheet).ReturnPropertyValue<bool>("bElasticity", true))
	{
		if (m_Speed > SCROLL_DEADZONE)
			ThumbRect.TranslateTop(FMath::RoundToInt32(m_Speed * -SCROLL_STICKINESS));
		else if (m_Speed < -SCROLL_DEADZONE)
			ThumbRect.TranslateBottom(FMath::RoundToInt32(m_Speed * -SCROLL_STICKINESS));
	}

	pStyleSheet->PaintBrush(pCanvas, "ScrollBar.Vertical.Background", TrackRect);
	ThumbRect.SetTop(FMax(TrackRect.GetTop(), ThumbRect.GetTop()));
	ThumbRect.SetBottom(FMin(TrackRect.GetBottom(), ThumbRect.GetBottom()));
	pStyleSheet->PaintBrush(pCanvas, "ScrollBar.Vertical.Thumb", ThumbRect);

	if (m_ContentHeight > m_WindowHeight)
		pStyleSheet->PaintBrush(pCanvas, "ScrollBar.Vertical.Thumb.Usable", ThumbRect);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FScrollBarVertical::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& LayoutSize) const
{
	const FStyleBrush& Brush = pStyleSheet->FindBrush("ScrollBar.Vertical.Background");
	return ivec2(Brush.GetWidth(), LayoutSize.y);
}

// ----------------------------------------------------------------
// Function:	GetThumbRect
// Description:	N/A
// ----------------------------------------------------------------
FCanvasRect FScrollBarVertical::GetThumbRect(const FCanvasRect& Rect) const
{
	int ThumbHeight = Rect.GetHeight();
	int ThumbPosition = 0;

	if (m_ContentHeight > m_WindowHeight)
	{
		const FStyleSheet* pStyleSheet = GetUserInterface()->GetStyleSheet();
		const FStyleBrush& Brush = pStyleSheet->FindBrush("ScrollBar.Vertical.Thumb");
		const int MinThumbHeight = FMax(Brush.GetHeight(), 24 * Brush.m_DisplayScale);
		const int64 TrackHeight = Rect.GetHeight();
		ThumbHeight = FMin(int(TrackHeight), FMax(int(TrackHeight * m_WindowHeight / m_ContentHeight), MinThumbHeight));

		const int64 ThumbTravel = Rect.GetHeight() - ThumbHeight;
		ThumbPosition = int(ThumbTravel * m_WindowPosition / (m_ContentHeight - m_WindowHeight));
	}

	FCanvasRect ThumbRect = FCanvasRect::SizeConstruct(ivec2(Rect.GetWidth(), ThumbHeight));
	ThumbRect.Align(Rect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, 0, ThumbPosition);

	return ThumbRect;
}

// ----------------------------------------------------------------
// Function:	GetArrowBrushes
// Description:	N/A
// ----------------------------------------------------------------
const FScrollBar::LArrowBrushes& FScrollBarVertical::GetArrowBrushes() const
{
	return SCROLL_VERTICAL_ARROW_BRUSHES;
}
