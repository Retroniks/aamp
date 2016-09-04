// ----------------------------------------------------------------
// File: channelview.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "channelview.h"

F_CLASS_REGISTER(AChannelView);

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void AChannelView::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	pCanvas->PaintRect(Rect, F_COLOR_GREY);
}
