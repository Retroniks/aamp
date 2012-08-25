// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_propertywidgets.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_event_generic.h>
#include <framework/input/inputdrv.h>
#include "ui_propertywidgets.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidget::FPropertyWidget()
{
	m_Label = FClassFactory::Create<FLabel>();
	m_Label->GetFlagsRef().Add(FWidget::FLAG_TEXT_ALIGN_RIGHT);

	m_pPropertyView = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	FCanvasRect LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
	FCanvasRect KeyRect;
	FCanvasRect ValueRect;

	CalculateKeyAndValueRects(LayoutRect, KeyRect, ValueRect);

	const FUIBrush* pBorderBrush = pStyleSheet->FindBrush("PROPERTYWIDGET");
	KeyRect -= pBorderBrush->m_TextureMargin;
	ValueRect -= FCanvasMargin(1);//pBorderBrush->m_TextureMargin;

	rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_Label, KeyRect);
	rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, GetValueWidget(), ValueRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	FCanvasRect KeyRect;
	FCanvasRect ValueRect;

	CalculateKeyAndValueRects(Rect, KeyRect, ValueRect);

	pStyleSheet->PaintBrush(pCanvas, "PROPERTYWIDGET", KeyRect);
	pStyleSheet->PaintBrush(pCanvas, "PROPERTYWIDGET", ValueRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FPropertyWidget::GetLocalDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const
{
	ivec2 NameDesiredSize = m_Label->GetDesiredSize(pStyleSheet, LayoutRect);
	ivec2 ValueDesiredSize = GetValueWidget()->GetDesiredSize(pStyleSheet, LayoutRect);

	//const FUIBrush* pBorderBrush = pStyleSheet->FindBrush("PROPERTYWIDGET");
	//ivec2 BorderSize = pBorderBrush->m_TextureMargin.GetSidesCombined();

	return ivec2(LayoutRect.GetWidth(), FMax(NameDesiredSize.y * 2, ValueDesiredSize.y /*+ BorderSize.y*/));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CalculateKeyAndValueRects
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::CalculateKeyAndValueRects(const FCanvasRect& LayoutRect, FCanvasRect& rKeyRect, FCanvasRect& rValueRect) const
{
	rKeyRect = LayoutRect;
	rKeyRect.MoveRight(-LayoutRect.GetWidth() / 2);

	rValueRect = LayoutRect;
	rValueRect.MoveLeft(LayoutRect.GetWidth() / 2);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::SetProperty(FPropertyGrid* pPropertyView, const FString& Key, FProperty::LType Type)
{
	m_Key = Key;
	m_Type = Type;
	m_pPropertyView = pPropertyView;
	//m_bReadOnly = bReadOnly;

	m_Label->SetText(Key);

	OnPropertyChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPropertyValueFromString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidget::SetPropertyValueFromString(const FString& Value)
{
	FProperty Property;
	Property.SetValue(m_Type, Value);

	if (m_Constraint)
		m_Constraint->ApplyConstraint(Property);

	m_pPropertyView->SetProperty(m_Key, Property);

	OnPropertyChanged();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPropertyValueAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FPropertyWidget::GetPropertyValueAsString() const
{
	FString Value;
	bool bValueOK = m_pPropertyView->GetProperty(m_Key).GetValueAsString(Value);
	F_ASSERT(bValueOK);
	return Value;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetTextBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidgetTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidgetTextBox::FPropertyWidgetTextBox()
{
	m_TextBox = FClassFactory::Create<FTextBox>();
	m_TextBox->SetTypeEvent("TextBox.Type");
	m_TextBox->GetTextBoxFlagsRef().Add(FTextBox::TEXTBOXFLAG_COMPACT);

	m_EventHandler.Register("TextBox.Type", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::OnTextBoxType>(this));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnTextBoxType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidgetTextBox::OnTextBoxType(const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Input> EventInput = Event;
	if (EventInput->GetInputEvent().IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanCodeEvent = EventInput->GetInputEvent().GetScanCodeEvent();
		if (ScanCodeEvent.IsPress() && ScanCodeEvent.GetScanCode() == F_INPUT_KEY_ENTER)
		{
			SetPropertyValueFromString(m_TextBox->GetText());
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPropertyChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidgetTextBox::OnPropertyChanged()
{
	m_TextBox->SetText(GetPropertyValueAsString());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FPropertyWidgetCheckBox);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyWidgetCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyWidgetCheckBox::FPropertyWidgetCheckBox()
{
	m_CheckBox = FClassFactory::Create<FCheckBox>();
	m_CheckBox->SetEvent("CheckBox.Change");

	m_EventHandler.Register("CheckBox.Change", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::OnCheckBoxChange>(this));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCheckBoxChange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidgetCheckBox::OnCheckBoxChange(const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_CheckBox> EventCheckBox = Event;
	bool bChecked = EventCheckBox->GetStatus() == FCheckBox::STATUS_CHECKED;
	SetPropertyValue(bChecked);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPropertyChanged
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyWidgetCheckBox::OnPropertyChanged()
{
	bool bChecked;
	GetPropertyValue(bChecked);

	if (bChecked)
	{
		m_CheckBox->SetText("True");
		m_CheckBox->SetStatus(FCheckBox::STATUS_CHECKED);
	}
	else
	{
		m_CheckBox->SetText("False");
		m_CheckBox->SetStatus(FCheckBox::STATUS_UNCHECKED);
	}
}
