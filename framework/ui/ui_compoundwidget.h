// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_compoundwidget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "ui_widget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCompoundWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCompoundWidget : public FWidget
{
	F_CLASS_DECLARE(FCompoundWidget, FWidget);

public:
	// Construct widget
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Adds a child widget
	virtual void AddChild(const FSharedPtr<FWidget>&, const FPropertyTreeHashKey&) pure;
	
	// Returns the padding that defines the empty space from the border to the first child widget
	const FCanvasMargin& GetPadding() const { return m_Padding; }

private:
	// The space from the border to the first child widget
	FCanvasMargin m_Padding;
};
