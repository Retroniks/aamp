// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_panel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/gui2/ui_compoundwidget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMapPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMapPanel : public FCompoundWidget
{
	F_CLASS_DECLARE(FMapPanel, FCompoundWidget);

	typedef FMap< int16, FSharedPtr<FWidget> > LChildrenMap;

public:
	// Adds a child
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);

protected:
	// Slot to children map
	LChildrenMap m_Children;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FLinearPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FLinearPanel : public FCompoundWidget
{
	F_CLASS_DECLARE(FLinearPanel, FCompoundWidget);

public:
	// Adds a child
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);

protected:
	// Array of children
	FArray< FSharedPtr<FWidget> > m_Children;
};
