// ----------------------------------------------------------------
// File: ui_widget_brush.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_widget_brush.h"

F_CLASS_REGISTER(FWidget_Brush);

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FWidget_Brush::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FUIBrush& Brush = pStyleSheet->FindBrush(Style.m_BrushName);
	return Brush.GetDimensions();
}
