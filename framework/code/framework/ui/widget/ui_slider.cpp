// ----------------------------------------------------------------
// File: ui_slider.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_slider.h"

F_CLASS_REGISTER(FSlider);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	Properties.GetPropertyValue("VALUE", m_Value);
	Properties.GetPropertyValue("SCRUB", m_bScrub);
	m_Event = Properties.ReturnPropertyValue<FString>("EVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FSlider::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const FStyleBrush& TrackBrush = pStyleSheet->FindBrush("SLIDER.TRACK");
	const FStyleBrush& HandleBrush = pStyleSheet->FindBrush("SLIDER.HANDLE");
	const FStyleBrush& ProgressBrush = pStyleSheet->FindBrush("SLIDER.PROGRESS");
	const int HandleBrushWidthHalf = HandleBrush.GetWidth() / 2;

	FCanvasRect TrackRect = Rect;
	TrackRect.TranslateLeft(HandleBrushWidthHalf);
	TrackRect.TranslateRight(-HandleBrushWidthHalf);
	TrackRect.SetHeight(TrackBrush.GetHeight());
	TrackRect.Align(Rect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_CENTER);
	TrackBrush.Paint(pCanvas, TrackRect);

	FCanvasRect ProgressRect = TrackRect;
	ProgressRect.SetWidth(FMath::RoundToInt32(m_Value * TrackRect.GetWidth()));
	ProgressBrush.Paint(pCanvas, ProgressRect);

	FCanvasRect HandleRect = FCanvasRect::SizeConstruct(HandleBrush.GetDimensions());
	HandleRect.Align(ProgressRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_CENTER, HandleBrushWidthHalf);
	HandleBrush.Paint(pCanvas, HandleRect);

	m_TrackRect = TrackRect;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FSlider::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& /*LayoutSize*/) const
{
	const FStyleBrush& Brush = pStyleSheet->FindBrush("SLIDER.TRACK");
	return Brush.GetDimensions();
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	GetUserInterface()->LockFocus(GetThis());

	if (InputState.IsDown(F_INPUT_MOUSE_0))
	{
		F_ASSERT(m_TrackRect.GetWidth() > 0);

		const ivec2 MousePosition = InputState.GetMousePosition();
		const float32 Fraction = FClamp01(float32(MousePosition.x - m_TrackRect.GetLeft()) / float32(m_TrackRect.GetWidth()));

		SetValue(Fraction, true);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::OnMouseRelease(const FInputState&, int /*Button*/)
{
	GetUserInterface()->UnlockFocus(GetThis());
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::OnMouseMove(const FInputState& InputState)
{
	if (m_bScrub && InputState.IsDown(F_INPUT_MOUSE_0))
	{
		F_ASSERT(m_TrackRect.GetWidth() > 0);

		const ivec2 MousePosition = InputState.GetMousePosition();
		const float32 Fraction = FClamp01(float32(MousePosition.x - m_TrackRect.GetLeft()) / float32(m_TrackRect.GetWidth()));

		SetValue(Fraction, true);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FSlider::SetValue(const float32 Value, bool bInvokeEvent)
{
	F_ASSERT(Value >= 0.0f && Value <= 1.0f);

	if (Value != m_Value)
	{
		m_Value = Value;
		Repaint();

		if (bInvokeEvent)
			InvokeEvent(m_Event, new LEventClass(m_Value));
	}
}
