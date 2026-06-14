// ----------------------------------------------------------------
// File: ui_dockhandle.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FDockHandle
// Description:	Drag handle strip placed at the top of a dockable panel
// ----------------------------------------------------------------
class FDockHandle : public FWidget
{
	F_CLASS_DECLARE(FDockHandle, FWidget);

	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};
