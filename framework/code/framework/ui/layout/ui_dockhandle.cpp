// ----------------------------------------------------------------
// File: ui_dockhandle.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_dockhandle.h"

F_CLASS_REGISTER(FDockHandle);

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FDockHandle::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor*, const ivec2& LayoutSize) const
{
	const FStyle& Style = GetStyle(pStyleSheet);
	const FStyleBrush& Brush = pStyleSheet->FindBrush(Style.m_BrushName);
	const int Height = Brush.GetHeight() > 0 ? Brush.GetHeight() : GetUserInterface()->ScaleToDisplay(16);
	return ivec2(LayoutSize.x, Height);
}
