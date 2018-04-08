// ----------------------------------------------------------------
// File: ui_separator.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_separator.h"

F_CLASS_REGISTER(FSeparatorVertical);

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FSeparatorVertical::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FUIBrush& Brush = pStyleSheet->FindBrush(Style.m_BrushName);
	return ivec2(LayoutSize.x, Brush.GetHeight());
}
