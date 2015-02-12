// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/widgets/ui_button.h>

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
	// Paint combo box
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

private:
};
