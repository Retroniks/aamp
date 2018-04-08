// ----------------------------------------------------------------
// File: ui_filllayout.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/flagfield.h>
#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FFillLayout
// Description: A single child that fills the entire layout rect
// ----------------------------------------------------------------
class FFillLayout : public FCompoundWidgetSingle
{
	F_CLASS_DECLARE(FFillLayout, FCompoundWidgetSingle);

public:
	// Arrange child
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// The desired size is the entire size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};
