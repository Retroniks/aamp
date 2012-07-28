// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_propertywidgets.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widgets/ui_label.h>
#include <framework/ui/widgets/ui_textbox.h>
#include <framework/ui/widgets/ui_checkbox.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyWidgetConstraint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPropertyWidgetConstraint : public FClass
{
	F_CLASS_DECLARE(FPropertyWidgetConstraint, FClass);

public:
	virtual bool OnCreate(const FPropertyTreeStringKey& Template, FProperty::LType PropertyType) pure;
	virtual void OnConstrain(FProperty& rProperty) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPropertyWidget : public FCompoundWidget
{
	F_CLASS_DECLARE(FPropertyWidget, FCompoundWidget);

public:
	FPropertyWidget();
	~FPropertyWidget() { }

	// Arrange name and value widgets
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Paint frame
	virtual void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Returns the widget used for editing or displaying the property value
	virtual FSharedPtr<FWidget> GetValueWidget() const pure;
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;
	// Not used but is a pure function
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>&, const FPropertyTreeHashKey&) { }
	// Not used but is a pure function
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const { }

protected:
	// Property key
	FString m_Key;
	// Property type
	FProperty::LType m_Type;
	// Property name
	FSharedPtr<FLabel> m_Label;
	// Value constraint
	FSharedPtr<FPropertyWidgetConstraint> m_Constraint;
	// True if read-only
	bool m_bReadOnly;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyWidgetTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPropertyWidgetTextBox : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetTextBox, FPropertyWidget);

public:
	FPropertyWidgetTextBox();
	~FPropertyWidgetTextBox() { }

	// Returns the text box
	virtual FSharedPtr<FWidget> GetValueWidget() const { return m_TextBox; }

private:
	// Editable property value
	FSharedPtr<FTextBox> m_TextBox;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyWidgetCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPropertyWidgetCheckBox : public FPropertyWidget
{
	F_CLASS_DECLARE(FPropertyWidgetCheckBox, FPropertyWidget);

public:
	FPropertyWidgetCheckBox();
	~FPropertyWidgetCheckBox() { }

	// Returns the check box
	virtual FSharedPtr<FWidget> GetValueWidget() const { return m_CheckBox; }

private:
	// Editable property value
	FSharedPtr<FCheckBox> m_CheckBox;
};
