// ----------------------------------------------------------------
// File: ui_widget_brush.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layout/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		FWidgetBrush
// Description: N/A
// ----------------------------------------------------------------
class FWidget_Brush : public FWidget
{
	F_CLASS_DECLARE(FWidget_Brush, FWidget);

public:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};
