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
	Properties.GetPropertyValue("BSCRUB", m_bScrub);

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

	const FStyleBrush& TrackBrush = pStyleSheet->FindBrush("Slider.Track");
	const FStyleBrush& HandleBrush = pStyleSheet->FindBrush("Slider.Handle");
	const FStyleBrush& ProgressBrush = pStyleSheet->FindBrush("Slider.Progress");
	const FPropertyMapHashKey& Properties = GetWidgetProperties(pStyleSheet);
	const int HandleWidth = HandleBrush.GetWidth();
	const int HalfWidth = HandleWidth / 2;

	FCanvasRect TrackRect = Rect;
	TrackRect.SetHeight(TrackBrush.GetHeight());
	TrackRect.Align(Rect, F_RECT_HALIGN_NONE, F_RECT_VALIGN_CENTER);

	int HandleMargin;
	if (Properties.GetPropertyValue("HandleMargin", HandleMargin))
	{
		HandleMargin = FMax(0, HandleMargin) * TrackBrush.m_DisplayScale;
		m_TrackRect = TrackRect;
		m_TrackRect.TranslateLeft(HandleMargin + HandleWidth - HalfWidth);
		m_TrackRect.TranslateRight(-HandleMargin - HalfWidth);
	}
	else
	{
		TrackRect.TranslateLeft(HalfWidth);
		TrackRect.TranslateRight(-HalfWidth);
		m_TrackRect = TrackRect;
	}

	if (TrackRect.GetWidth() > 0)
	{
		TrackBrush.Paint(pCanvas, TrackRect);

		FCanvasRect ProgressRect = TrackRect;
		ProgressRect.SetRight(m_TrackRect.GetLeft() + FMath::RoundToInt32(m_Value * FMax(0, m_TrackRect.GetWidth())));
		ProgressBrush.Paint(pCanvas, ProgressRect);

		FCanvasRect HandleRect = FCanvasRect::SizeConstruct(HandleBrush.GetDimensions());
		HandleRect.Align(ProgressRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_CENTER, HalfWidth);
		HandleBrush.Paint(pCanvas, HandleRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FSlider::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& /*LayoutSize*/) const
{
	const FStyleBrush& Brush = pStyleSheet->FindBrush("Slider.Track");
	return Brush.GetDimensions();
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && GetUserInterface()->LockFocus(GetThis()))
	{
		UpdateFromMousePosition(InputState, false);

		m_bDragging = true;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::OnMouseRelease(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && m_bDragging)
	{
		m_bDragging = false;

		UpdateFromMousePosition(InputState, true);
		GetUserInterface()->UnlockFocus(GetThis());
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FSlider::OnMouseMove(const FInputState& InputState)
{
	if (m_bDragging)
		UpdateFromMousePosition(InputState, false);

	return m_bDragging;
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description:	N/A
// ----------------------------------------------------------------
void FSlider::SetValue(const float32 Value, bool bInvokeEvent)
{
	// Discard external value changes when scrubbing
	if (m_bDragging == false)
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
}

// ----------------------------------------------------------------
// Function:	UpdateFromMousePosition
// Description:	N/A
// ----------------------------------------------------------------
void FSlider::UpdateFromMousePosition(const FInputState& InputState, bool bRelease)
{
	if (m_TrackRect.GetWidth() > 0)
	{
		const ivec2 MousePosition = InputState.GetMousePosition();
		const float32 Value = FClamp01(float32(MousePosition.x - m_TrackRect.GetLeft()) / float32(m_TrackRect.GetWidth()));

		if (Value != m_Value)
		{
			m_Value = Value;
			Repaint();

			if (bRelease || m_bScrub)
				InvokeEvent(m_Event, new LEventClass(m_Value));
		}
		else if (bRelease)
		{
			InvokeEvent(m_Event, new LEventClass(m_Value));
		}
	}
}
