// ----------------------------------------------------------------
// File: ui_propertywidgets.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_compoundwidget.h>
#include "ui_propertyunit.h"
#include "ui_propertygrid.h"

class FLabel;
class FSlider;
class FTextBox;
class FCheckBox;
class FComboBox;
class FColorWidget;
class FPropertyWidget;

// ----------------------------------------------------------------
// Class:		FPropertyWidgetConstraint
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetConstraint : public FClass
{
	F_CLASS_DECLARE(FPropertyWidgetConstraint, FClass);

public:
	// Construct constraint
	virtual bool Construct(const FPropertyMapStringKey&) pure;
	// Apply constraint
	virtual void ApplyConstraint(FProperty&) pure;
	// Create the appropriate widget for this type of constraint (slider etc) or returns nullptr
	virtual FSharedPtr<FPropertyWidget> NewCustomPropertyWidget(const FSharedPtr<FWidget>& Parent) pure;
};

// ----------------------------------------------------------------
// Class:		FPropertyWidget
// Description:	Representing a single editable property
// ----------------------------------------------------------------
class FPropertyWidget : public FCompoundWidget
{
	F_CLASS_DECLARE(FPropertyWidget, FCompoundWidget);

public:
	// Construct
	virtual void Construct() override;
	// Arrange name and value widgets
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Paint frame
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns all child widgets
	virtual void GetChildren(FArray<FSharedPtr<FWidget>>& rChildren) const override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Initialize widget
	virtual bool SetWidgetProperties(const FPropertyMapStringKey&) { return true; }
	// Callback when a property is changed
	virtual void OnPropertyChanged();
	// Returns true if the value widget is expanded across the entire property field
	virtual bool GetExpandedView(FDuration& /*rTimeSinceExpand*/) const { return false; }
	// Returns the widget used for editing or displaying the property value
	virtual FSharedPtr<FWidget> GetValueWidget() const pure;

	// Initialize property widget
	void Initialize(FPropertyGrid* pPropertyGrid, const FStringKey& Key, const FString& DisplayName, FProperty::LType Type, bool bReadOnly, bool bUnknown);
	// Set constraint
	void SetConstraint(const FSharedPtr<FPropertyWidgetConstraint>& Constraint) { m_Constraint = Constraint; }
	// Calculates the rectangles for the key and value widgets. Returns true if an animation is ongoing
	bool CalculateKeyAndValueRects(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect, FCanvasRect& rKeyRect, FCanvasRect& rValueRect) const;

	// Set property. Type must match type during Initialize
	void SetProperty(FProperty&);
	// Get property
	const FProperty& GetProperty() const;
	// Get property value as a string
	FString GetPropertyValueAsString() const;
	// Set property value
	template <typename T> void SetPropertyValue(const T& Value);
	// Get property value
	template <typename T> void GetPropertyValue(T& rValue);

protected:
	// Pointer to the property view this widget belongs to
	FPropertyGrid* m_pPropertyGrid = nullptr;
	// Property key
	FStringKey m_Key;
	// Property type
	FProperty::LType m_Type = FProperty::T_UNASSIGNED;
	// Property name
	FSharedPtr<FLabel> m_Label;
	// Value constraint
	FSharedPtr<FPropertyWidgetConstraint> m_Constraint;
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// True if read-only
	bool m_bReadOnly = false;
	// True if the value of this property is not the real value
	bool m_bUnknown = false;
};

// ----------------------------------------------------------------
// Function:	SetPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FPropertyWidget::SetPropertyValue(const T& Value)
{
	FProperty Property;
	Property.SetValue(Value);

	SetProperty(Property);
}

// ----------------------------------------------------------------
// Function:	GetPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FPropertyWidget::GetPropertyValue(T& rValue)
{
	m_pPropertyGrid->GetProperty(m_Key).GetValue(rValue);
}

// ----------------------------------------------------------------
// Class:		FPropertyWidgetTextBox
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetTextBox : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetTextBox, FPropertyWidget);

public:
	FPropertyWidgetTextBox();
	~FPropertyWidgetTextBox();

	// Construct
	virtual void Construct() override;
	// Initialize widget
	virtual bool SetWidgetProperties(const FPropertyMapStringKey&) override;
	// Returns the text box
	virtual FSharedPtr<FWidget> GetValueWidget() const override;
	// Returns true the value widget is expanded across the entire property field
	virtual bool GetExpandedView(FDuration& rTimeSinceExpand) const override;

private:
	// Callback when a property is changed
	virtual void OnPropertyChanged() override;
	// Set property value from a string
	void SetPropertyValueFromString(const FString& Value);
	// Text box type event
	bool Event_TextBoxType(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Text box focus event
	bool Event_TextBoxFocus(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Text box focus lost event
	bool Event_TextBoxFocusLost(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	// Editable property value
	FSharedPtr<FTextBox> m_TextBox;
	// Point in time when m_bExpandedView was changed
	FTime m_ExpandStartTime;
	// If true the value widget is expanded across the entire property field
	bool m_bExpandedView;
	// Unit used to present and parse the value
	FPropertyUnit::LType m_Unit = FPropertyUnit::TYPE_NONE;
};

// ----------------------------------------------------------------
// Class:		FPropertyWidgetFloat
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetFloat : public FPropertyWidgetTextBox
{
	F_CLASS_DECLARE(FPropertyWidgetFloat, FPropertyWidgetTextBox);

public:
	FPropertyWidgetFloat() : m_bLocked(false), m_bMouseQuadric(true), m_MouseSensitivity(1.0f / 64.0f) { }

	// Click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Release event
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Move event
	virtual bool OnMouseMove(const FInputState&) override;

	// Initialize widget
	virtual bool SetWidgetProperties(const FPropertyMapStringKey&) override;

private:
	bool m_bLocked;
	bool m_bMouseQuadric;
	float32 m_MouseSensitivity;
};

// ----------------------------------------------------------------
// Class:		FPropertyWidgetSlider
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetSlider : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetSlider, FPropertyWidget);

public:
	FPropertyWidgetSlider();
	~FPropertyWidgetSlider();

	// Construct
	virtual void Construct() override;
	// Returns the check box
	virtual FSharedPtr<FWidget> GetValueWidget() const override;

private:
	// Callback when a property is changed
	virtual void OnPropertyChanged() override;
	// Check box changed event
	bool Event_SliderChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	// Editable property value
	FSharedPtr<FSlider> m_Slider;
};

// ----------------------------------------------------------------
// Class:		FPropertyWidgetCheckBox
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetCheckBox : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetCheckBox, FPropertyWidget);

public:
	FPropertyWidgetCheckBox();
	~FPropertyWidgetCheckBox();

	// Construct
	virtual void Construct() override;
	// Returns the check box
	virtual FSharedPtr<FWidget> GetValueWidget() const override;

private:
	// Callback when a property is changed
	virtual void OnPropertyChanged() override;
	// Check box changed event
	bool Event_CheckBoxChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	// Editable property value
	FSharedPtr<FCheckBox> m_CheckBox;
};

// ----------------------------------------------------------------
// Class:		FPropertyWidgetComboBox
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetComboBox : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetComboBox, FPropertyWidget);

public:
	FPropertyWidgetComboBox();
	~FPropertyWidgetComboBox();

	// Construct
	virtual void Construct() override;
	// Initialize widget
	virtual bool SetWidgetProperties(const FPropertyMapStringKey&) override;
	// Returns the check box
	virtual FSharedPtr<FWidget> GetValueWidget() const override;

private:
	// Callback when a property is changed
	virtual void OnPropertyChanged() override;
	// Combo box value changed event
	bool Event_ComboValueChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	// Editable property value
	FSharedPtr<FComboBox> m_ComboBox;
};

// ----------------------------------------------------------------
// Class:		FPropertyWidgetColor
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetColor : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetColor, FPropertyWidget);

public:
	FPropertyWidgetColor();
	~FPropertyWidgetColor();

	// Construct
	virtual void Construct() override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the check box
	virtual FSharedPtr<FWidget> GetValueWidget() const override;

private:
	// Callback when a property is changed
	virtual void OnPropertyChanged() override;
	// Color changed event
	bool Event_OnColorChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	// Editable property value
	FSharedPtr<FColorWidget> m_ColorWidget;
};
