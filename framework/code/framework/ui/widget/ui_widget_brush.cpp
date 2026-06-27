// ----------------------------------------------------------------
// File: ui_widget_brush.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include "ui_widget_brush.h"

F_CLASS_REGISTER(FWidget_Brush);

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FWidget_Brush::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	if (Style.m_BrushName.IsValidKey())
		pStyleSheet->PaintBrush(pCanvas, Style.m_BrushName, Rect, m_Color);
}

// ----------------------------------------------------------------
// Function:	SetColor
// Description:	N/A
// ----------------------------------------------------------------
void FWidget_Brush::SetColor(const FColor32& Color)
{
	if (m_Color != Color)
	{
		m_Color = Color;
		Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FWidget_Brush::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& /*LayoutSize*/) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FStyleBrush& Brush = pStyleSheet->FindBrush(Style.m_BrushName);
	return Brush.GetDimensions();
}
