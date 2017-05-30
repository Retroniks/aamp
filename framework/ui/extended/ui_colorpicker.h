// ----------------------------------------------------------------
// File: ui_colorpicker.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/widget/ui_popupwindow.h>
#include <framework/base/types/color.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_buffer.h>

class FTextBox;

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

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override { return ivec2(0); }
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Set current color
	void SetColor(const FColor32& Color);
	// Returns current color
	const FColor32& GetColor() const { return m_Color; }

private:
	// Async event that opens the color picker window
	bool Event_OpenColorPicker(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Async event that is called when color picker is closed
	bool Event_SetColor(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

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

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Mouse click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Mouse release event
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Mouse leave event
	virtual void OnMouseLeave(const FInputState&) override { m_bPicking = false; }
	// Mouse move event
	virtual bool OnMouseMove(const FInputState&) override;

	// Set HSV color
	virtual void SetHSV(const vec3& HSV);

protected:
	// Render attrib
	FGpuAttrib m_Attrib;
	// Render constants containing the HSV value
	FGpuBufferUniquePtr m_Constants;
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
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Set HSV color
	virtual void SetHSV(const vec3& HSV) override;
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
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Set HSV color
	virtual void SetHSV(const vec3& HSV) override;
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
	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Set current color
	void SetColor(const FColor32& RGB, const vec3& HSV, bool bUpdateH = true, bool bUpdateSV = true);
	// Returns the picked color
	const FColor32& GetPickedColor() { return m_Color; }

	// Invoked everytime the color changes
	FDelegate1<const FColor32&> m_OnColorChanged;

	// Create a new color picker instance
	static FSharedPtr<FColorPicker> New(FUserInterface*);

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
	// Changing kelvin value
	bool Event_OnChangeKelvin(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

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
	// Kelvin text box
	FSharedPtr<FTextBox> m_TextBoxKelvin;
	// Current color
	FColor32 m_Color;
};
