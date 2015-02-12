// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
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
