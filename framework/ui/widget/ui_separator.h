// ----------------------------------------------------------------
// File: ui_separator.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FSeparatorVertical
// Description: N/A
// ----------------------------------------------------------------
class FSeparatorVertical : public FWidget
{
	F_CLASS_DECLARE(FSeparatorVertical, FWidget);

	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};
