// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/widget/ui_menu.h>
#include <framework/ui/layout/ui_stacklayout.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include "ui_combobox.h"

F_CLASS_REGISTER(FComboBox);

// ----------------------------------------------------------------
// Function:	FComboBox
// Description: N/A
// ----------------------------------------------------------------
FComboBox::FComboBox()
{
	m_iSelected = -1;
}

// ----------------------------------------------------------------
// Function:	~FComboBox
// Description: N/A
// ----------------------------------------------------------------
FComboBox::~FComboBox()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FComboBox::Construct(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Event = Properties.GetPropertyValue<FString>("EVENT", "");
	m_DropDownStyle = Properties.GetPropertyValue<FString>("DROPDOWNSTYLE", "FMenu");

	Properties.GetArrayValues("VALUES", m_Values);

	int iSelected;
	if (Properties.GetPropertyValue("SELECTED", iSelected))
		SetSelected(iSelected);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FComboBox::OnMouseClick(const FInputState& InputState, int Button)
{
	LSuperClass::OnMouseClick(InputState, Button);

	const auto LayerLayout = GetArranged().FindParent<FLayerLayout>();

	m_Menu = CreateMenu();
	m_Menu->SetEventReceiver(GetThis());
	m_Menu->Open(LayerLayout, GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FComboBox::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	ivec2 TextOffset;

	if (m_Menu && m_Menu->IsOpen())
	{
		pStyleSheet->PaintBrush(pCanvas, "BUTTON.DOWN", Rect);
		TextOffset = ivec2(1, 1);
	}
	else
		pStyleSheet->PaintBrush(pCanvas, "BUTTON.UP", Rect);

	const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
	const FColor32& TextColor = GetTextColor(pStyleSheet);

	if (m_Values.IsValidIndex(m_iSelected))
	{
		const FCanvasRect TextRect = Rect - GetPadding(pStyleSheet);
		pCanvas->PaintText(TextRect + TextOffset, m_Values[m_iSelected], pFont, TextColor, F_TEXTSTYLE_ALIGN_V_CENTER);
	}

	pStyleSheet->PaintBrush(pCanvas, "COMBOBOX.ARROW", Rect + TextOffset);
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description: N/A
// ----------------------------------------------------------------
void FComboBox::SetSelected(const int iValue)
{
	F_ASSERT(m_Values.IsValidIndex(iValue));
	m_iSelected = iValue;
	m_CachedDesiredSize.MarkDirty();
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description: N/A
// ----------------------------------------------------------------
void FComboBox::SetSelected(const FString& Value)
{
	m_iSelected = m_Values.Find(Value);
	F_ASSERT(m_iSelected != F_ARRAY_INVALID_POSITION);

	m_CachedDesiredSize.MarkDirty();
}

// ----------------------------------------------------------------
// Function:	SetDropDownValues
// Description: N/A
// ----------------------------------------------------------------
void FComboBox::SetDropDownValues(const FArray<FString>& Values)
{
	m_Values = Values;
	m_CachedDesiredSize.MarkDirty();
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FComboBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	if (m_CachedDesiredSize.IsDirty(pStyleSheet))
	{
		const FFont* pFont = pStyleSheet->GetFont(GetStyle(pStyleSheet));
		ivec2 Measure = ivec2(0, 0);

		if (m_Values.IsValidIndex(m_iSelected))
			Measure = pTextProcessor->Measure(m_Values[m_iSelected], pFont, 0);

		m_CachedDesiredSize.Refresh(pStyleSheet, Measure);
	}

	return m_CachedDesiredSize;
}

// ----------------------------------------------------------------
// Function:	Event_SetValue
// Description: N/A
// ----------------------------------------------------------------
bool FComboBox::Event_SetValue(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	F_ASSERT(Event->GetSource()->IsClass<FMenuItemButton>());

	for (int iValue = 0; iValue < m_Values.GetNum(); iValue++)
	{
		if (Event->GetName() == GetMenuItemEventName(iValue))
		{
			SetSelected(iValue);

			if (IsArranged())
				InvokeEvent(m_Event, new FWidgetEvent);

			break;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateMenu
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FMenu> FComboBox::CreateMenu()
{
	m_EventHandler.Clear();

	// Create stack layout forming the menu
	auto StackLayout = FClassFactory::Create<FStackLayout>();

	for (int iValue = 0; iValue < m_Values.GetNum(); iValue++)
	{
		const FStringHash EventName = GetMenuItemEventName(iValue);

		// Create menu item widgets
		auto Label = FClassFactory::Create<FLabel>();
		Label->SetText(m_Values[iValue]);

		auto Button = FClassFactory::Create<FMenuItemButton>();
		Button->AddChild(Label);
		Button->SetEvent(EventName);
		StackLayout->AddChild(Button);

		// Register click event
		m_EventHandler.Register(EventName, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SetValue>(this));
	}

	auto Menu = FClassFactory::Create<FMenu>();
	Menu->SetChild(StackLayout);

	if (m_DropDownStyle)
		Menu->SetStyle(m_DropDownStyle);

	return Menu;
}

// ----------------------------------------------------------------
// Function:	GetMenuItemEventName
// Description: N/A
// ----------------------------------------------------------------
FStringHash FComboBox::GetMenuItemEventName(int iItem)
{
	return FStringFormat("FComboBox:SelectMenuItem_%iValue", iItem);
}
