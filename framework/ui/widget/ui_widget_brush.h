// ----------------------------------------------------------------
// File: ui_widget_brush.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FWidgetBrush
// Description:	N/A
// ----------------------------------------------------------------
class FWidget_Brush : public FWidget
{
	F_CLASS_DECLARE(FWidget_Brush, FWidget);

public:
	// Paint this widget
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Set color of brush
	void SetColor(const FColor32& Color);

private:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	FColor32 m_Color;
};
