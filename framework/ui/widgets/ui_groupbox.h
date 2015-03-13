// ----------------------------------------------------------------
// File: ui_groupbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/containers/string.h>
#include <framework/ui/layouts/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		FGroupBox
// Description: N/A
// ----------------------------------------------------------------
class FGroupBox : public FFillLayout
{
	F_CLASS_DECLARE(FGroupBox, FFillLayout);

public:
	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Arrange
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

	// Set caption
	void SetCaption(const FString& Caption) { m_Caption = Caption; }

private:
	FString m_Caption;
};
