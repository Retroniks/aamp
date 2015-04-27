// ----------------------------------------------------------------
// File: ui_groupbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/ui/layout/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		FGroupBox
// Description: N/A
// ----------------------------------------------------------------
class FGroupBox : public FFillLayout
{
	F_CLASS_DECLARE(FGroupBox, FFillLayout);

public:
	// Construct
	virtual bool Construct(const FPropertyTreeStringKey&) override;
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Arrange
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	// Set caption
	void SetCaption(const FString& Caption) { m_Caption = Caption; }

private:
	FString m_Caption;
};
