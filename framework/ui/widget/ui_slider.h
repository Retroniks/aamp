// ----------------------------------------------------------------
// File: ui_slider.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_event.h>

// ----------------------------------------------------------------
// Class:		FSlider
// Description: N/A
// ----------------------------------------------------------------
class FSlider : public FWidget
{
	F_CLASS_DECLARE(FSlider, FWidget);

public:
	typedef FWidgetEvent_Parameter<fp32> LEventClass;

	FSlider() : m_Value(0.0f) { }

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint slider
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FInputState&) override;
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(const FInputState&, int Delta);

	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Set value in interval [0,1]
	void SetValue(const fp32 Value, bool bInvokeEvent);

private:
	FStringHash m_Event;

	mutable FCanvasRect m_TrackRect;
	mutable fp32 m_Value;
};
