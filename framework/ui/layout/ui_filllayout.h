// ----------------------------------------------------------------
// File: ui_filllayout.h
//
// Copyright (C) Markus Buretorp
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
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;
	// The desired size is the entire size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
};
