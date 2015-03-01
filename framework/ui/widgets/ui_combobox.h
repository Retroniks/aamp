// ----------------------------------------------------------------
// File: ui_combobox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/widgets/ui_menu.h>

class FMenu;

// ----------------------------------------------------------------
// Class:		FButton
// Description: N/A
// ----------------------------------------------------------------
class FComboBox : public FWidget
{
	F_CLASS_DECLARE(FComboBox, FWidget);

public:
	// Construct combo box
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Mouse click event
	virtual bool OnMouseClick(const FInputState&, int Button);
	// Paint combo box
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

	// TBA
	void SetValue(const int iValue);
	// Set dropdown values
	void SetValues(const FArray<FString>& Values) { m_Values = Values; }

private:
	// Calculates the buttons desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;
	// Create menu for selecting item
	FSharedPtr<FMenu> CreateMenu();

private:
	FArray<FString> m_Values;
	FSharedPtr<FMenu> m_Menu;
	int m_iValue;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
