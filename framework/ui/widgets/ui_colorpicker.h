// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_colorpicker.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_event.h>
#include <framework/graphics/util/color.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FColorPicker
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FColorPicker : public FWidget
{
	F_CLASS_DECLARE(FColorPicker, FWidget);

public:
	FColorPicker() : m_bExpanded(false) { }

	//// Construct
	//virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const ivec2& LayoutSize) const;

	// Set picked color
	void SetPickedColor(const FColor32& Color) { m_Color = Color; }
	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Returns true if expanded
	bool IsExpanded() const { return m_bExpanded; }

private:
	bool m_bExpanded;
	FColor32 m_Color;
	FStringHash m_Event;
};
