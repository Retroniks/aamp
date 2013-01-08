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
// Class:		FColorWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FColorWidget : public FWidget
{
	F_CLASS_DECLARE(FColorWidget, FWidget);

public:
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const { return LayoutSize; }

	// Set color
	void SetColor(const FColor32& Color) { m_Color = Color; }
	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }

private:
	FColor32 m_Color;
	FStringHash m_Event;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FColorPicker
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FColorPicker : public FWidget
{
	F_CLASS_DECLARE(FColorPicker, FWidget);

public:
	//// Construct
	//virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Returns the picked color
	const FColor32& GetPickedColor() { return m_Color; }

private:
	FColor32 m_Color;
	FStringHash m_Event;
};
