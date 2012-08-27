// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_util.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FLabel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FLabel : public FWidget
{
	F_CLASS_DECLARE(FLabel, FWidget);

public:
	FLabel();
	~FLabel() { }

	// Construct label
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint label
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

	// Set label text
	void SetText(const FString& Text);

protected:
	// Calculates the labels desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const;

private:
	// Label text
	FString m_Text;
	// Cached desired size since measure strings is expensive
	mutable FCachedDesiredSize m_CachedDesiredSize;
};
