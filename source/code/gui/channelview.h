// ----------------------------------------------------------------
// File: channelview.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		AMainFrame
// Description: N/A
// ----------------------------------------------------------------
class AChannelView : public FWidget
{
	F_CLASS_DECLARE(AChannelView, FWidget);

public:
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
};
