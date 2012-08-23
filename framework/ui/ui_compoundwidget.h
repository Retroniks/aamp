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
	// Returns the widgets preferred size including the margin
	virtual ivec2 GetDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

	// Finds a specific widget in the hierarchy
	FSharedPtr<FWidget> FindChild(const FStringHash& Name);

	// Set padding
	void SetPadding(const FCanvasMargin& Padding) { m_Padding = Padding; }
	// Returns the padding that defines the empty space from the border to the first child widget
	const FCanvasMargin& GetPadding(const FUIStyle*) const { return m_Padding; }

private:
	// The space from the border to the first child widget
	FCanvasMargin m_Padding;
};
