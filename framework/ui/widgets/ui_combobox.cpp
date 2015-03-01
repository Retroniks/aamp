// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/widgets/ui_menu.h>
#include <framework/ui/layouts/ui_stacklayout.h>
#include "ui_combobox.h"

F_CLASS_REGISTER(FComboBox);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FComboBox::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetArrayValues("VALUES", m_Values);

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

	pCanvas->PaintText(Rect + TextOffset, m_Values[m_iValue], pFont, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);

	pStyleSheet->PaintBrush(pCanvas, "COMBOBOX.ARROW", Rect + TextOffset);
}

// ----------------------------------------------------------------
// Function:	SetValue
// Description: N/A
// ----------------------------------------------------------------
void FComboBox::SetValue(const int iValue)
{
	F_ASSERT(m_Values.IsValidIndex(iValue));
	m_iValue = iValue;
}

// ----------------------------------------------------------------
// Function:	CreateMenu
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FMenu> FComboBox::CreateMenu()
{
	FSharedPtr<FStackLayout> StackLayout = FClassFactory::Create<FStackLayout>();

	for (int i = 0; i < m_Values.GetLength(); i++)
	{
		FSharedPtr<FLabel> Label = FClassFactory::Create<FLabel>();
		Label->SetText(m_Values[i]);

		FSharedPtr<FMenuItemButton> Button = FClassFactory::Create<FMenuItemButton>();
		Button->AddChild(Label);
		Button->SetEvent("Test");
		StackLayout->AddChild(Button);
	}

	FSharedPtr<FMenu> Menu = FClassFactory::Create<FMenu>();
	Menu->SetChild(StackLayout);

	return Menu;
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
		const ivec2 Measure = pTextProcessor->Measure(m_Values[m_iValue], pFont, 0);

		m_CachedDesiredSize.Refresh(pStyleSheet, Measure);
	}

	return m_CachedDesiredSize;
}
