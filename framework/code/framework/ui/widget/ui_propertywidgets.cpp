// ----------------------------------------------------------------
// File: ui_propertywidgets.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui.h>
#include <framework/base/system/system.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/widget/ui_label.h>
#include <framework/ui/widget/ui_slider.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/widget/ui_checkbox.h>
#include <framework/ui/widget/ui_combobox.h>
#include <framework/ui/extended/ui_colorpicker.h>
#include <framework/input/inputdrv.h>
#include "ui_propertywidgets.h"

// ----------------------------------------------------------------
// Class:		FPropertyWidgetConstraint_Clamp
// Description:	N/A
// ----------------------------------------------------------------
class FPropertyWidgetConstraint_Clamp : public FPropertyWidgetConstraint
{
	F_CLASS_DECLARE(FPropertyWidgetConstraint_Clamp, FPropertyWidgetConstraint);

public:
	virtual bool Construct(const FPropertyMapStringKey& Template) override
	{
		if (!Template.IsProperty("Min"))
		{
			FLog::Warning("FPropertyWidgetConstraint_Clamp: 'MIN' key is missing from clamp property constraint");
			return false;
		}
		if (!Template.IsProperty("Max"))
		{
			FLog::Warning("FPropertyWidgetConstraint_Clamp: 'MAX' key is missing from clamp property constraint");
			return false;
		}

		m_Min = Template.GetProperty("Min");
		m_Max = Template.GetProperty("Max");
		m_bSlider = Template.ReturnPropertyValue("bSlider", true);

		F_ASSERT(m_Min.GetType() == m_Max.GetType());

		return true;
	}

	virtual void ApplyConstraint(FProperty& rProperty) override
	{
		F_ASSERT(m_Min.GetType() == rProperty.GetType());

		if (rProperty.GetType() == FProperty::T_FLOAT32)
		{
			rProperty.m_Value_Float = FClamp(rProperty.m_Value_Float, m_Min.m_Value_Float, m_Max.m_Value_Float);
		}
		else if (rProperty.GetType() == FProperty::T_INT32)
		{
			rProperty.m_Value_Int32 = FClamp(rProperty.m_Value_Int32, m_Min.m_Value_Int32, m_Max.m_Value_Int32);
		}
		else if (rProperty.GetType() == FProperty::T_VEC2)
		{
			rProperty.m_Value_Vec2[0] = FClamp(rProperty.m_Value_Vec2[0], m_Min.m_Value_Vec2[0], m_Max.m_Value_Vec2[0]);
			rProperty.m_Value_Vec2[1] = FClamp(rProperty.m_Value_Vec2[1], m_Min.m_Value_Vec2[1], m_Max.m_Value_Vec2[1]);
		}
		else if (rProperty.GetType() == FProperty::T_VEC3)
		{
			rProperty.m_Value_Vec3[0] = FClamp(rProperty.m_Value_Vec3[0], m_Min.m_Value_Vec3[0], m_Max.m_Value_Vec3[0]);
			rProperty.m_Value_Vec3[1] = FClamp(rProperty.m_Value_Vec3[1], m_Min.m_Value_Vec3[1], m_Max.m_Value_Vec3[1]);
			rProperty.m_Value_Vec3[2] = FClamp(rProperty.m_Value_Vec3[2], m_Min.m_Value_Vec3[2], m_Max.m_Value_Vec3[2]);
		}
		else if (rProperty.GetType() == FProperty::T_VEC4)
		{
			rProperty.m_Value_Vec4[0] = FClamp(rProperty.m_Value_Vec4[0], m_Min.m_Value_Vec4[0], m_Max.m_Value_Vec4[0]);
			rProperty.m_Value_Vec4[1] = FClamp(rProperty.m_Value_Vec4[1], m_Min.m_Value_Vec4[1], m_Max.m_Value_Vec4[1]);
			rProperty.m_Value_Vec4[2] = FClamp(rProperty.m_Value_Vec4[2], m_Min.m_Value_Vec4[2], m_Max.m_Value_Vec4[2]);
			rProperty.m_Value_Vec4[3] = FClamp(rProperty.m_Value_Vec4[3], m_Min.m_Value_Vec4[3], m_Max.m_Value_Vec4[3]);
		}
		else
			F_ASSERT_MSG(false, "Unsupported type");
	}

	virtual FSharedPtr<FPropertyWidget> NewCustomPropertyWidget(const FSharedPtr<FWidget>& Parent) override
	{
		if (m_bSlider && Parent)
			return Parent->New<FPropertyWidgetSlider>();

		return nullptr;
	}

	FProperty GetPropertyFromFraction(float32 Fraction) const
	{
		F_ASSERT(Fraction >= 0.0f && Fraction <= 1.0f);

		FProperty Property;

		if (m_Min.GetType() == FProperty::T_INT32)
			Property.SetValue(FMath::RoundToInt32(m_Min.m_Value_Int32 + Fraction * (m_Max.m_Value_Int32 - m_Min.m_Value_Int32)));
		else if (m_Min.GetType() == FProperty::T_FLOAT32)
			Property.SetValue(m_Min.m_Value_Float + Fraction * (m_Max.m_Value_Float - m_Min.m_Value_Float));
		else
			F_ASSERT_MSG(false, "Unsupported type");

		return Property;
	}

	float32 GetFractionFromProperty(const FProperty& Property) const
	{
		F_ASSERT(m_Min.GetType() == Property.GetType());

		if (m_Min.GetType() == FProperty::T_INT32)
			return float32(Property.m_Value_Int32 - m_Min.m_Value_Int32) / float32(m_Max.m_Value_Int32 - m_Min.m_Value_Int32);
		else if (m_Min.GetType() == FProperty::T_FLOAT32)
			return (Property.m_Value_Float - m_Min.m_Value_Float) / (m_Max.m_Value_Float - m_Min.m_Value_Float);
		else
			F_ASSERT_MSG(false, "Unsupported type");

		return 0.0f;
	}

private:
	FProperty m_Min;
	FProperty m_Max;
	bool m_bSlider = false;
};

F_CLASS_REGISTER(FPropertyWidgetConstraint_Clamp);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::Construct()
{
	LSuperClass::Construct();

	m_Label = New<FLabel>();
	m_Label->SetStyle("FPropertyWidget.Key");
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	FCanvasRect KeyRect;
	FCanvasRect ValueRect;

	if (CalculateKeyAndValueRects(pStyleSheet, m_Arranged.GetRect(), KeyRect, ValueRect))
		Rearrange();

	m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Label, KeyRect);
	m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, GetValueWidget(), ValueRect);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	FCanvasRect KeyRect;
	FCanvasRect ValueRect;

	CalculateKeyAndValueRects(pStyleSheet, Rect, KeyRect, ValueRect);

	if (m_bReadOnly)
	{
		pStyleSheet->PaintBrush(pCanvas, "PropertyWidget.ReadOnly", KeyRect);
		pStyleSheet->PaintBrush(pCanvas, "PropertyWidget.ReadOnly", ValueRect);
	}
	else if (m_bUnknown)
	{
		pStyleSheet->PaintBrush(pCanvas, "PropertyWidget.Unknown", KeyRect);
		pStyleSheet->PaintBrush(pCanvas, "PropertyWidget.Unknown", ValueRect);
	}
	else
	{
		pStyleSheet->PaintBrush(pCanvas, "PropertyWidget", KeyRect);
		pStyleSheet->PaintBrush(pCanvas, "PropertyWidget", ValueRect);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FPropertyWidget::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const ivec2 NameDesiredSize = m_Label->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
	const ivec2 ValueDesiredSize = GetValueWidget()->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

	return ivec2(LayoutSize.x, FMax(NameDesiredSize.y, ValueDesiredSize.y));
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::GetChildren(FArray<FSharedPtr<FWidget>>& rChildren) const
{
	rChildren.Clear();
	rChildren.PushBack(m_Label);
	rChildren.PushBack(GetValueWidget());
}

// ----------------------------------------------------------------
// Function:	CalculateKeyAndValueRects
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidget::CalculateKeyAndValueRects(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect, FCanvasRect& rKeyRect, FCanvasRect& rValueRect) const
{
	FDuration TimeSinceExpand;
	float32 AnimTime = 1.0f;
	int KeyWidth = Rect.GetWidth() / 2;

	if (GetExpandedView(TimeSinceExpand))
	{
		if (pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE))
		{
			const FStyle& Style = GetStyle(pStyleSheet);
			AnimTime = FMath::SinStep(0.0f, float32(Style.m_AnimDuration.ToSecondsF64()), float32(TimeSinceExpand.ToSecondsF64()));
			KeyWidth = FMath::RoundToInt32(KeyWidth * (1.0f - AnimTime));
		}
		else
			KeyWidth = 0;
	}

	rKeyRect = Rect;
	rKeyRect.SetWidth(KeyWidth);

	rValueRect = Rect;
	rValueRect.TranslateLeft(rKeyRect.GetWidth());

	return AnimTime < 1.0f;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::Initialize(FPropertyGrid* pPropertyGrid, const FStringKey& Key, const FString& DisplayName, FProperty::LType Type, bool bReadOnly, bool bUnknown)
{
	m_Key = Key;
	m_Type = Type;
	m_bReadOnly = bReadOnly;
	m_pPropertyGrid = pPropertyGrid;

	m_Label->SetText(DisplayName);

	OnPropertyChanged();

	// Unknown flag needs to be set after OnPropertyChanged since that call modifies that value
	m_bUnknown = bUnknown;
}

// ----------------------------------------------------------------
// Function:	SetProperty
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::SetProperty(FProperty& rProperty)
{
	F_ASSERT(m_Type == rProperty.GetType());

	if (!m_bReadOnly)
	{
		if (m_Constraint)
			m_Constraint->ApplyConstraint(rProperty);

		m_pPropertyGrid->SetProperty(m_Key, rProperty);

		OnPropertyChanged();
	}
}

// ----------------------------------------------------------------
// Function:	GetProperty
// Description:	N/A
// ----------------------------------------------------------------
const FProperty& FPropertyWidget::GetProperty() const
{
	return m_pPropertyGrid->GetProperty(m_Key);
}

// Function:	GetPropertyValueAsString
// Description:	N/A
// ----------------------------------------------------------------
FString FPropertyWidget::GetPropertyValueAsString() const
{
	FString Value;
	F_VERIFY( m_pPropertyGrid->GetProperty(m_Key).GetValueAsString(Value) );
	return Value;
}

// ----------------------------------------------------------------
// Function:	OnPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidget::OnPropertyChanged()
{
	if (m_pPropertyGrid->IsPropertyChanged(m_Key))
		m_Label->SetStyle("FPropertyWidget.Key.Changed");
	else
		m_Label->SetStyle("FPropertyWidget.Key");

	Repaint();

	m_bUnknown = false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetTextBox);

// ----------------------------------------------------------------
// Function:	FPropertyWidgetTextBox
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetTextBox::FPropertyWidgetTextBox() : m_bExpandedView(false)
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyWidgetTextBox
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetTextBox::~FPropertyWidgetTextBox()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetTextBox::Construct()
{
	LSuperClass::Construct();

	constexpr FStringHash TypeEvent = "FPropertyWidgetTextBox.TextBox:OnType";
	constexpr FStringHash FocusEvent = "FPropertyWidgetTextBox.TextBox:OnFocus";
	constexpr FStringHash FocusLostEvent = "FPropertyWidgetTextBox.TextBox:OnFocusLost";

	m_TextBox = New<FTextBox>();
	m_TextBox->SetStyle("FPropertyWidget.Value");
	m_TextBox->SetTypeEvent(TypeEvent);
	m_TextBox->SetFocusEvent(FocusEvent);
	m_TextBox->SetFocusLostEvent(FocusLostEvent);
	m_TextBox->GetTextBoxFlagsRef().Add(FTextBox::TEXTBOXFLAG_COMPACT);

	m_EventHandler.Register(TypeEvent, FDelegateFactory::Create<&LThisClass::Event_TextBoxType>(this));
	m_EventHandler.Register(FocusEvent, FDelegateFactory::Create<&LThisClass::Event_TextBoxFocus>(this));
	m_EventHandler.Register(FocusLostEvent, FDelegateFactory::Create<&LThisClass::Event_TextBoxFocusLost>(this));
}

// ----------------------------------------------------------------
// Function:	SetWidgetProperties
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetTextBox::SetWidgetProperties(const FPropertyMapStringKey& Properties)
{
	FString Suffix;
	if (Properties.GetPropertyValue("Suffix", Suffix))
		m_TextBox->SetSuffix(Suffix);

	FString Unit;
	if (Properties.GetPropertyValue("Unit", Unit))
	{
		if (!FPropertyUnit::GetTypeFromString(Unit, m_Unit))
		{
			FLog::Warning("FPropertyWidgetTextBox: Unknown unit '%s'", Unit.GetPtr());
			return false;
		}
	}

	return LSuperClass::SetWidgetProperties(Properties);
}

// ----------------------------------------------------------------
// Function:	GetValueWidget
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FPropertyWidgetTextBox::GetValueWidget() const
{
	return m_TextBox;
}

// ----------------------------------------------------------------
// Function:	OnPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetTextBox::OnPropertyChanged()
{
	FPropertyWidget::OnPropertyChanged();

	if (m_Unit == FPropertyUnit::TYPE_NONE)
	{
		m_TextBox->SetText(GetPropertyValueAsString());
	}
	else
	{
		FString Text;
		FString Suffix;
		if (m_Unit == FPropertyUnit::TYPE_CLOCK)
		{
			F_ASSERT(m_Type == FProperty::T_INT32);
			int32 Value;
			GetPropertyValue(Value);
			FPropertyUnit::Format(m_Unit, FTimeOfDay::FromMilliseconds(Value), Text, Suffix);
		}
		else
		{
			float32 Value;
			GetPropertyValue(Value);
			FPropertyUnit::Format(m_Unit, Value, Text, Suffix);
		}

		m_TextBox->SetText(Text);
		m_TextBox->SetSuffix(Suffix);
	}

	if (m_bReadOnly)
		m_TextBox->GetTextBoxFlagsRef().Add(FTextBox::TEXTBOXFLAG_READONLY);
	else
		m_TextBox->GetTextBoxFlagsRef().Remove(FTextBox::TEXTBOXFLAG_READONLY);
}

// ----------------------------------------------------------------
// Function:	SetPropertyValueFromString
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetTextBox::SetPropertyValueFromString(const FString& Value)
{
	if (m_Unit == FPropertyUnit::TYPE_NONE)
	{
		FProperty Property;
		Property.SetValue(m_Type, Value);
		SetProperty(Property);
		return;
	}

	if (m_Unit == FPropertyUnit::TYPE_CLOCK)
	{
		F_ASSERT(m_Type == FProperty::T_INT32);
		FTimeOfDay ParsedValue;
		if (FPropertyUnit::Parse(m_Unit, Value, ParsedValue))
			SetPropertyValue(ParsedValue.ToMilliseconds());
		else
			OnPropertyChanged();
	}
	else
	{
		float32 ParsedValue;
		if (FPropertyUnit::Parse(m_Unit, Value, ParsedValue))
			SetPropertyValue(ParsedValue);
		else
			OnPropertyChanged();
	}
}

// ----------------------------------------------------------------
// Function:	Event_TextBoxType
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetTextBox::Event_TextBoxType(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Input> EventInput = Event;
	if (EventInput->GetInputEvent().IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanCodeEvent = EventInput->GetInputEvent().GetScanCodeEvent();
		if (ScanCodeEvent.IsPress() && ScanCodeEvent.GetScanCode() == F_INPUT_KEY_RETURN)
		{
			// Enter: Update value and kill focus
			SetPropertyValueFromString(m_TextBox->GetText());
			pUI->SetFocusedWidget(nullptr);
		}
		else if (ScanCodeEvent.IsPress() && ScanCodeEvent.GetScanCode() == F_INPUT_KEY_ESC)
		{
			// Esc: Kill focus
			pUI->SetFocusedWidget(nullptr);
		}
	}

	// Expand value view if text is too long
	const bool bExpand = m_TextBox->GetTextClippedLastPaint();
	if (!m_bExpandedView && bExpand)
	{
		m_bExpandedView = true;
		m_ExpandStartTime = FPlatform::GetMonotonicTime();
		Rearrange();
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_TextBoxFocus
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetTextBox::Event_TextBoxFocus(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	// Expand value view if text is too long
	if (m_TextBox->GetTextClippedLastPaint())
	{
		m_bExpandedView = true;
		m_ExpandStartTime = FPlatform::GetMonotonicTime();
		Rearrange();
	}
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_TextBoxFocusLost
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetTextBox::Event_TextBoxFocusLost(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	if (m_Unit != FPropertyUnit::TYPE_NONE)
		OnPropertyChanged();

	// Contract value view
	if (m_bExpandedView)
	{
		m_bExpandedView = false;
		m_ExpandStartTime = FPlatform::GetMonotonicTime();
		Rearrange();
	}
	return true;
}

// ----------------------------------------------------------------
// Function:	GetExpandedView
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetTextBox::GetExpandedView(FDuration& rTimeSinceExpand) const
{
	rTimeSinceExpand = FPlatform::GetMonotonicTime() - m_ExpandStartTime;
	return m_bExpandedView;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetFloat);

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetFloat::OnMouseClick(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		m_bLocked = GetUserInterface()->LockFocus(GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetFloat::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && m_bLocked)
	{
		GetUserInterface()->UnlockFocus(GetThis());
		m_bLocked = false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetFloat::OnMouseMove(const FInputState& InputState)
{
	if (m_bLocked)
	{
		const vec2& MouseMovement = InputState.GetMouseMovement();

		float32 Delta;
		float32 Value = 0.0f;

		if (FMath::Abs(MouseMovement[0]) > FMath::Abs(MouseMovement[1]))
			Delta = MouseMovement[0];
		else
			Delta = MouseMovement[1];

		if (m_bMouseQuadric)
			Delta = FMath::Sign(Delta) * Delta * Delta;

		GetPropertyValue(Value);
		SetPropertyValue(Value + m_MouseSensitivity * Delta);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	SetWidgetProperties
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetFloat::SetWidgetProperties(const FPropertyMapStringKey& Properties)
{
	Properties.GetPropertyValue("MouseSensitivity", m_MouseSensitivity);

	return LSuperClass::SetWidgetProperties(Properties);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetSlider);

// ----------------------------------------------------------------
// Function:	FPropertyWidgetSlider
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetSlider::FPropertyWidgetSlider()
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyWidgetSlider
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetSlider::~FPropertyWidgetSlider()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetSlider::Construct()
{
	LSuperClass::Construct();

	constexpr FStringHash EventName = "FPropertyWidgetSlider.Slider:OnChanged";

	m_Slider = New<FSlider>();
	m_Slider->SetStyle("FPropertyWidget.Value");
	m_Slider->SetEvent(EventName);

	m_EventHandler.Register(EventName, FDelegateFactory::Create<&LThisClass::Event_SliderChanged>(this));
}

// ----------------------------------------------------------------
// Function:	GetValueWidget
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FPropertyWidgetSlider::GetValueWidget() const
{
	return m_Slider;
}

// ----------------------------------------------------------------
// Function:	OnPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetSlider::OnPropertyChanged()
{
	FPropertyWidget::OnPropertyChanged();

	const FSharedPtr<FPropertyWidgetConstraint_Clamp> ClampConstraint = m_Constraint;
	const FProperty& Property = GetProperty();
	const float32 Fraction = ClampConstraint->GetFractionFromProperty(Property);

	m_Slider->SetValue(Fraction, false);
}

// ----------------------------------------------------------------
// Function:	Event_SliderChanged
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetSlider::Event_SliderChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FPropertyWidgetConstraint_Clamp> ClampConstraint = m_Constraint;
	const FSharedPtr<FSlider::LEventClass> EventSlider = Event;
	const float32 Fraction = EventSlider->GetParameter();

	FProperty Property = ClampConstraint->GetPropertyFromFraction(Fraction);
	SetProperty(Property);

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetCheckBox);

// ----------------------------------------------------------------
// Function:	FPropertyWidgetCheckBox
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetCheckBox::FPropertyWidgetCheckBox()
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyWidgetCheckBox
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetCheckBox::~FPropertyWidgetCheckBox()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetCheckBox::Construct()
{
	LSuperClass::Construct();

	constexpr FStringHash EventName = "FPropertyWidgetCheckBox.CheckBox:OnChanged";

	m_CheckBox = New<FCheckBox>();
	m_CheckBox->SetStyle("FPropertyWidget.Value");
	m_CheckBox->SetEvent(EventName);

	m_EventHandler.Register(EventName, FDelegateFactory::Create<&LThisClass::Event_CheckBoxChanged>(this));
}

// ----------------------------------------------------------------
// Function:	GetValueWidget
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FPropertyWidgetCheckBox::GetValueWidget() const
{
	return m_CheckBox;
}

// ----------------------------------------------------------------
// Function:	OnPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetCheckBox::OnPropertyChanged()
{
	FPropertyWidget::OnPropertyChanged();

	bool bChecked;
	GetPropertyValue(bChecked);

	if (bChecked)
		m_CheckBox->SetStatus(FCheckBox::STATUS_CHECKED);
	else
		m_CheckBox->SetStatus(FCheckBox::STATUS_UNCHECKED);
}

// ----------------------------------------------------------------
// Function:	Event_CheckBoxChanged
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetCheckBox::Event_CheckBoxChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FCheckBox::LEventClass> EventCheckBox = Event;
	const bool bChecked = EventCheckBox->GetParameter() == FCheckBox::STATUS_CHECKED;
	SetPropertyValue(bChecked);
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetComboBox);

// ----------------------------------------------------------------
// Function:	FPropertyWidgetComboBox
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetComboBox::FPropertyWidgetComboBox()
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyWidgetComboBox
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetComboBox::~FPropertyWidgetComboBox()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetComboBox::Construct()
{
	LSuperClass::Construct();

	constexpr FStringHash EventName = "FPropertyWidgetComboBox.ComboBox:OnChanged";

	m_ComboBox = New<FComboBox>();
	m_ComboBox->SetEvent(EventName);

	m_EventHandler.Register(EventName, FDelegateFactory::Create<&LThisClass::Event_ComboValueChanged>(this));
}

// ----------------------------------------------------------------
// Function:	SetWidgetProperties
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetComboBox::SetWidgetProperties(const FPropertyMapStringKey& Propeties)
{
	FArray<FString> Values;

	if (!Propeties.GetArrayValues("Values", Values))
		return false;

	m_ComboBox->SetValues(Values);

	return true;
}

// ----------------------------------------------------------------
// Function:	GetValueWidget
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FPropertyWidgetComboBox::GetValueWidget() const
{
	return m_ComboBox;
}

// ----------------------------------------------------------------
// Function:	OnPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetComboBox::OnPropertyChanged()
{
	if (m_Type == FProperty::T_STRING)
	{
		FString Value;
		GetPropertyValue(Value);
		m_ComboBox->SetSelected(Value);
	}
	else if (m_Type == FProperty::T_INT32)
	{
		int iValue;
		GetPropertyValue(iValue);
		m_ComboBox->SetSelected(iValue);
	}
	else
		F_ASSERT_MSG(false, "Unsupported property value for combobox widget, must be either int or string.");
}

// ----------------------------------------------------------------
// Function:	Event_ComboValueChanged
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetComboBox::Event_ComboValueChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	if (m_Type == FProperty::T_STRING)
		SetPropertyValue(m_ComboBox->GetSelectedValue());
	else if (m_Type == FProperty::T_INT32)
		SetPropertyValue(m_ComboBox->GetSelectedIndex());
	else
		F_ASSERT_MSG(false, "Unsupported property value for combobox widget, must be either int or string.");

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetColor);

// ----------------------------------------------------------------
// Function:	FPropertyWidgetColor
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetColor::FPropertyWidgetColor()
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyWidgetColor
// Description:	N/A
// ----------------------------------------------------------------
FPropertyWidgetColor::~FPropertyWidgetColor()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetColor::Construct()
{
	LSuperClass::Construct();

	m_ColorWidget = New<FColorWidget>();
	m_ColorWidget->SetStyle("FPropertyWidget.Value");

	m_EventHandler.Register("FColorWidget:OnColorChanged", FDelegateFactory::Create<&LThisClass::Event_OnColorChanged>(this));
}

// ----------------------------------------------------------------
// Function:	GetValueWidget
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FPropertyWidgetColor::GetValueWidget() const
{
	return m_ColorWidget;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FPropertyWidgetColor::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const ivec2 NameDesiredSize = m_Label->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);
	return ivec2(LayoutSize.x, NameDesiredSize.y);
}

// ----------------------------------------------------------------
// Function:	OnPropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyWidgetColor::OnPropertyChanged()
{
	FPropertyWidget::OnPropertyChanged();

	vec3 Color;
	GetPropertyValue(Color);

	m_ColorWidget->SetColor(FColor32(Color));
}

// ----------------------------------------------------------------
// Function:	Event_OnColorChanged
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyWidgetColor::Event_OnColorChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FColorWidget> ColorWidget = Event->GetSource();
	const FColor32& Color = ColorWidget->GetColor();

	SetPropertyValue(Color.ToVec3());

	return true;
}
