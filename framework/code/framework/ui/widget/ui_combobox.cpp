// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_menu.h>
#include <framework/ui/layout/ui_stacklayout.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include "ui_combobox.h"

F_CLASS_REGISTER(FComboBox);

// ----------------------------------------------------------------
// Function:	FComboBox
// Description:	N/A
// ----------------------------------------------------------------
FComboBox::FComboBox()
{
	m_iSelected = -1;
}

// ----------------------------------------------------------------
// Function:	~FComboBox
// Description:	N/A
// ----------------------------------------------------------------
FComboBox::~FComboBox()
{
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FComboBox::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_Event = Properties.ReturnPropertyValue<FString>("Event", "");
	m_DropDownStyle = Properties.ReturnPropertyValue<FString>("DropDownStyle", "FMenu");

	Properties.GetArrayValues("Values", m_Values);

	int iSelected;
	if (Properties.GetPropertyValue("Selected", iSelected))
		SetSelected(iSelected);

	return true;
}

// ----------------------------------------------------------------
// Function:	SaveUserSettings
// Description:	N/A
// ----------------------------------------------------------------
void FComboBox::SaveUserSettings(FPropertyMapStringKey& rSettings) const
{
	if (m_Values.IsValidIndex(m_iSelected))
		rSettings.SetPropertyValue("Selected", m_iSelected);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FComboBox::OnMouseClick(const FInputState& InputState, int Button)
{
	if (GetFlags().IsSet(FLAG_DISABLED))
		return false;

	LSuperClass::OnMouseClick(InputState, Button);

	const auto LayerLayout = FindParent<FLayerLayout>();

	m_Menu = CreateMenu();
	m_Menu->SetEventReceiver(GetThis());
	m_Menu->Open(LayerLayout, GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FComboBox::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	const bool bDisabled = GetFlags().IsSet(FLAG_DISABLED);
	ivec2 TextOffset;

	if (bDisabled)
	{
		pStyleSheet->PaintBrush(pCanvas, "ComboBox.Disabled", Rect);
	}
	else if (m_Menu && m_Menu->IsOpen())
	{
		pStyleSheet->PaintBrush(pCanvas, "ComboBox.Down", Rect);
		TextOffset = ivec2(GetUserInterface()->ScaleToDisplay(1));
	}
	else
	{
		pStyleSheet->PaintBrush(pCanvas, "ComboBox.Up", Rect);
	}

	const FStyle& Style = GetStyle(pStyleSheet);
	const FFont* pFont = pStyleSheet->GetFont(Style);
	const FColor32& TextColor = bDisabled ? pStyleSheet->GetColor(F_UI_COLOR_TEXT_DISABLED) : GetTextColor(pStyleSheet);

	if (m_Values.IsValidIndex(m_iSelected))
	{
		const FCanvasRect TextRect = GetContentRect(pStyleSheet, Rect);
		pCanvas->PaintText(TextRect.GetTranslated(TextOffset), m_Values[m_iSelected], pFont, TextColor, F_TEXTSTYLE_ALIGN_V_CENTER | Style.GetTextStyle());
	}

	if (bDisabled)
		pStyleSheet->PaintBrush(pCanvas, "ComboBox.Arrow.Disabled", Rect.GetTranslated(TextOffset));
	else
		pStyleSheet->PaintBrush(pCanvas, "ComboBox.Arrow", Rect.GetTranslated(TextOffset));
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description:	N/A
// ----------------------------------------------------------------
void FComboBox::SetSelected(int iValue)
{
	if (iValue != m_iSelected)
	{
		m_iSelected = iValue;
		m_CachedDesiredSize.MarkDirty();

		Rearrange();
	}
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description:	N/A
// ----------------------------------------------------------------
void FComboBox::SetSelected(const FString& Value)
{
	const auto Index = m_Values.Find(Value);
	if (Index.IsValid())
		SetSelected(*Index);
}

// ----------------------------------------------------------------
// Function:	SetValues
// Description:	N/A
// ----------------------------------------------------------------
void FComboBox::SetValues(const FArray<FString>& Values)
{
	m_Values = Values;
	m_CachedDesiredSize.MarkDirty();

	Rearrange();
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FComboBox::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& /*LayoutSize*/) const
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
// Description:	N/A
// ----------------------------------------------------------------
bool FComboBox::Event_SetValue(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	F_ASSERT(Event->GetSource()->IsClass<FMenuItemButton>());
	if (GetFlags().IsSet(FLAG_DISABLED))
		return true;

	for (int iValue = 0; iValue < m_Values.GetNum(); iValue++)
	{
		if (Event->GetName() == GetMenuItemEventName(iValue))
		{
			SetSelected(iValue);
			InvokeEvent(m_Event, new FWidgetEvent);
			break;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateMenu
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FMenu> FComboBox::CreateMenu()
{
	m_EventHandler.Clear();

	// Create stack layout forming the menu
	auto StackLayout = New<FStackLayout>();

	for (int iValue = 0; iValue < m_Values.GetNum(); iValue++)
	{
		const FStringHash EventName = GetMenuItemEventName(iValue);

		// Create menu item widgets
		auto Label = New<FLabel>();
		Label->SetStyle("FMenuItem.Label");
		Label->SetText(m_Values[iValue]);

		auto Button = New<FMenuItemButton>();
		Button->AddChild(Label);
		Button->SetEvent(EventName);
		StackLayout->AddChild(Button);

		// Register click event
		m_EventHandler.Register(EventName, FDelegateFactory::Create<&LThisClass::Event_SetValue>(this));
	}

	auto Menu = New<FMenu>();
	Menu->SetChild(StackLayout);

	if (m_DropDownStyle.IsValidKey())
		Menu->SetStyle(m_DropDownStyle);

	return Menu;
}

// ----------------------------------------------------------------
// Function:	GetMenuItemEventName
// Description:	N/A
// ----------------------------------------------------------------
FStringHash FComboBox::GetMenuItemEventName(int iItem)
{
	return FStringFormat("FComboBox:SelectMenuItem_%iValue", iItem);
}
