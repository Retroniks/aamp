// ----------------------------------------------------------------
// File: ui_separator.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layouts/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		FSeparatorVertical
// Description: N/A
// ----------------------------------------------------------------
class FSeparatorVertical : public FWidget
{
	F_CLASS_DECLARE(FSeparatorVertical, FWidget);

public:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;
};
