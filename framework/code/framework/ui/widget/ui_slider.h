// ----------------------------------------------------------------
// File: ui_slider.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FSlider
// Description:	N/A
// ----------------------------------------------------------------
class FSlider : public FWidget
{
	F_CLASS_DECLARE(FSlider, FWidget);

public:
	using LEventClass = FWidgetEvent_Parameter<float32>;

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint slider
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FInputState&) override;

	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Set value in interval [0,1]
	void SetValue(const float32 Value, bool bInvokeEvent);

private:
	// Update slider value based on mouse position
	void UpdateFromMousePosition(const FInputState&, bool bMouseRelease);

private:
	// Event to trigger when value is changed
	FStringHash m_Event;
	// Current value in interval [0,1]
	float32 m_Value = 0.0f;
	// If the slider should emit events when dragging
	bool m_bScrub = true;
	// If the slider is currently being dragged
	bool m_bDragging = false;

	// Last updated track rect
	mutable FCanvasRect m_TrackRect;
};
