// ----------------------------------------------------------------
// File: ui_colorpicker.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/widgets/ui_window.h>
#include <framework/graphics/util/color.h>

// ----------------------------------------------------------------
// Class:		FColorWidget
// Description: N/A
// ----------------------------------------------------------------
class FColorWidget : public FWidget
{
	F_CLASS_DECLARE(FColorWidget, FWidget);

public:
	FColorWidget();
	~FColorWidget() { }

	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const { return LayoutSize; }

	// Set color
	void SetColor(const FColor32& Color) { m_Color = Color; }

private:
	FColor32 m_Color;
};

// ----------------------------------------------------------------
// Class:		FColorPicker_HSL
// Description: N/A
// ----------------------------------------------------------------
class FColorPicker_HSL : public FWidget
{
	F_CLASS_DECLARE(FColorPicker_HSL, FWidget);

public:
	FColorPicker_HSL();
	~FColorPicker_HSL() { }

	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Mouse click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button) { m_bSelecting = true; return true; }
	// Mouse release event
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button) { m_bSelecting = false; return true; }
	// Mouse leave event
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&) { m_bSelecting = false; }
	// Mouse move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&) pure;

	void BuildTexture(const vec3& HSL);

protected:
	mutable FCanvasRect m_LastRect;
	mutable FTexture m_Texture;
	mutable bool m_bStaleTexture;
	bool m_bSelecting;
};

// ----------------------------------------------------------------
// Class:		FColorPicker_H
// Description: N/A
// ----------------------------------------------------------------
class FColorPicker_H : public FColorPicker_HSL
{
	F_CLASS_DECLARE(FColorPicker_H, FColorPicker_HSL);

public:
	FColorPicker_H() { }
	~FColorPicker_H() { }

	// Mouse move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&);

	//// Calculates the desired size
	//virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const { return LayoutSize; }
	//// Returns the event handler
	//virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

private:
};

// ----------------------------------------------------------------
// Class:		FColorPicker_SL
// Description: N/A
// ----------------------------------------------------------------
class FColorPicker_SL : public FColorPicker_HSL
{
	F_CLASS_DECLARE(FColorPicker_SL, FColorPicker_HSL);

public:
	FColorPicker_SL() { }
	~FColorPicker_SL() { }

	// Mouse move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&);
};

// ----------------------------------------------------------------
// Class:		FColorPicker
// Description: N/A
// ----------------------------------------------------------------
class FColorPicker : public FWindow
{
	F_CLASS_DECLARE(FColorPicker, FWindow);

public:
	FColorPicker();
	~FColorPicker() { }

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
