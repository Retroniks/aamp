// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/widgets/ui_button.h>

class FMenu;

// ----------------------------------------------------------------
// Class:		FButton
// Description: N/A
// ----------------------------------------------------------------
class FComboBox : public FButton
{
	F_CLASS_DECLARE(FComboBox, FButton);

public:
	// Construct combo box
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Mouse click event
	virtual bool OnMouseClick(const FInputState&, int Button);
	// Paint combo box
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

private:
	// Create menu for selecting item
	FSharedPtr<FMenu> CreateMenu();
};
