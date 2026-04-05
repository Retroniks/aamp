// ----------------------------------------------------------------
// File: ui_label.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FLabel
// Description:	N/A
// ----------------------------------------------------------------
class FLabel : public FWidget
{
	F_CLASS_DECLARE(FLabel, FWidget);

public:
	// Setup label
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint label
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

	// Set label text
	void SetText(const FString& Text);
	// Set usage text to show when no text have been set
	void SetUsageText(const FString&);

protected:
	// Calculates the labels desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the text style
	int GetTextStyle(const FStyleSheet*) const;

private:
	FString m_Text;
	FString m_UsageText;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
