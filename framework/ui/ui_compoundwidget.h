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
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>&, const FPropertyTreeHashKey&) pure;
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const pure;

	// Finds a specific widget in the hierarchy
	FSharedPtr<FWidget> FindChild(const FStringHash& Name);

	// Returns the padding that defines the empty space from the border to the first child widget
	const FCanvasMargin& GetPadding() const { return m_Padding; }

protected:
	// The space from the border to the first child widget
	FCanvasMargin m_Padding;
};
