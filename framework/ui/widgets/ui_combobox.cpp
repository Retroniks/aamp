// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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
	
	SetText("<ComboBox>");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FComboBox::OnMouseClick(const FInputState& InputState, int Button)
{
	FButton::OnMouseClick(InputState, Button);

	auto Menu = CreateMenu();
	auto LayerLayout = GetArranged().FindParent<FLayerLayout>();
	Menu->Open(LayerLayout, GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FComboBox::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);

	if (GetStatus() == FButton::STATUS_DOWN)
		pStyleSheet->PaintBrush(pCanvas, "COMBOBOX.ARROW", Rect + ivec2(1, 1));
	else
		pStyleSheet->PaintBrush(pCanvas, "COMBOBOX.ARROW", Rect);
}

// ----------------------------------------------------------------
// Function:	CreateMenu
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FMenu> FComboBox::CreateMenu()
{
	FSharedPtr<FStackLayout> StackLayout = FClassFactory::Create<FStackLayout>();

	for (int i = 0; i < 10; i++)
	{
		FSharedPtr<FLabel> Label = FClassFactory::Create<FLabel>();
		Label->SetText("Item");

		FSharedPtr<FMenuItemButton> Button = FClassFactory::Create<FMenuItemButton>();
		Button->AddChild(Label);
		StackLayout->AddChild(Button);
	}

	FSharedPtr<FMenu> Menu = FClassFactory::Create<FMenu>();
	Menu->SetChild(StackLayout);

	return Menu;
}
