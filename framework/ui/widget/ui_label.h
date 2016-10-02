// ----------------------------------------------------------------
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FLabel
// Description: N/A
// ----------------------------------------------------------------
class FLabel : public FWidget
{
	F_CLASS_DECLARE(FLabel, FWidget);

public:
	FLabel();
	~FLabel() { }

	// Construct label
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Paint label
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

	// Set label text
	void SetText(const FString& Text);

protected:
	// Calculates the labels desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the text style
	int GetTextStyle(const FStyleSheet*) const;

private:
	FString m_Text;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
