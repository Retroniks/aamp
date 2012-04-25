// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_panel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/gui2/gui_compoundwidget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPanel : public FCompoundWidget
{
	F_CLASS_DECLARE(FPanel, FCompoundWidget);

	typedef FMap< int16, FSharedPtr<FWidget> > LChildrenMap;

public:
	// Construct panel
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Adds a child
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);

protected:
	// Adds a child to a specific slot
	void AddChild(const FSharedPtr<FWidget>& Widget, int LayoutSlot);

	// The space around child widgets
	FCanvasMargin m_ChildMargin;
	// The space from the border to the first child widget
	FCanvasMargin m_Padding;
	// Slot to children map
	LChildrenMap m_Children;
};
