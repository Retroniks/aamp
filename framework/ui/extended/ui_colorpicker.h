// ----------------------------------------------------------------
// File: ui_colorpicker.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/widgets/ui_window.h>
#include <framework/ui/widgets/ui_textbox.h>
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

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const { return ivec2(0); }
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Set current color
	void SetColor(const FColor32& Color);
	// Returns current color
	const FColor32& GetColor() const { return m_Color; }

private:
	// Async event that opens the color picker window
	bool Event_OpenColorPicker(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Async event that is called when color picker is closed
	bool Event_SetColor(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	// Pointer to user interface
	FUserInterface* m_pUI;
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Current color
	FColor32 m_Color;
	// If true color picker dialog can be opened to change this color
	bool m_bPickable;
};

// ----------------------------------------------------------------
// Class:		FColorPickerHSVComponent
// Description: N/A
// ----------------------------------------------------------------
class FColorPickerHSVComponent : public FWidget
{
	F_CLASS_DECLARE(FColorPickerHSVComponent, FWidget);

	struct LProgramConstants
	{
		vec3 m_HSV;
	};

public:
	FColorPickerHSVComponent();
	~FColorPickerHSVComponent() { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Mouse click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Mouse release event
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	// Mouse leave event
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&) { m_bPicking = false; }
	// Mouse move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&);

	// Set HSV color
	virtual void SetHSV(const vec3& HSV);

protected:
	// Render attrib
	FRenderAttrib m_Attrib;
	// Render constants containing the HSV value
	FRenderBuffer m_Constants;
	// Event to trigger when color is changed
	FStringHash m_Event;
	// Current HSV coordinate (Hue or Saturation + Value) 
	vec2 m_HSVCoordinate;
	// True if we are picking
	bool m_bPicking;

};

// ----------------------------------------------------------------
// Class:		FColorPickerHComponent
// Description: N/A
// ----------------------------------------------------------------
class FColorPickerHComponent : public FColorPickerHSVComponent
{
	F_CLASS_DECLARE(FColorPickerHComponent, FColorPickerHSVComponent);

public:
	FColorPickerHComponent();
	~FColorPickerHComponent() { }

	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Set HSV color
	virtual void SetHSV(const vec3& HSV);
	// Returns Hue color component
	fp32 GetH() const;
};

// ----------------------------------------------------------------
// Class:		FColorPickerSVComponent
// Description: N/A
// ----------------------------------------------------------------
class FColorPickerSVComponent : public FColorPickerHSVComponent
{
	F_CLASS_DECLARE(FColorPickerSVComponent, FColorPickerHSVComponent);

public:
	FColorPickerSVComponent();
	~FColorPickerSVComponent() { }

	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Set HSV color
	virtual void SetHSV(const vec3& HSV);
	// Returns Saturation and Value color components
	vec2 GetSV() const;
};

// ----------------------------------------------------------------
// Class:		FColorPicker
// Description: N/A
// ----------------------------------------------------------------
class FColorPicker : public FPopupWindow
{
	F_CLASS_DECLARE(FColorPicker, FPopupWindow);

public:
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Create all child widgets
	void CreateLayout(const FPropertyTreeHashKey& Layout);
	// Set current color
	void SetColor(const FColor32& RGB, const vec3& HSV, bool bUpdateH = true, bool bUpdateSV = true);
	// Returns the picked color
	const FColor32& GetPickedColor() { return m_Color; }

	// Invoked everytime the color changes
	FDelegate1<const FColor32&> OnColorChanged;

private:
	// Clicking OK
	bool Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Clicking cancel
	bool Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Changing H value
	bool Event_OnChangeH(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Changing SV value
	bool Event_OnChangeSV(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Changing R value
	bool Event_OnChangeR(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Changing G value
	bool Event_OnChangeG(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Changing B value
	bool Event_OnChangeB(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Changing hex value
	bool Event_OnChangeHex(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Current color widget
	FSharedPtr<FColorWidget> m_ColorWidget;
	// Hue picker
	FSharedPtr<FColorPickerHComponent> m_PickerH;
	// Saturation and value picker
	FSharedPtr<FColorPickerSVComponent> m_PickerSV;
	// R text box
	FSharedPtr<FTextBox> m_TextBoxR;
	// G text box
	FSharedPtr<FTextBox> m_TextBoxG;
	// B text box
	FSharedPtr<FTextBox> m_TextBoxB;
	// Hex text box
	FSharedPtr<FTextBox> m_TextBoxHex;
	// Current color
	FColor32 m_Color;
};
