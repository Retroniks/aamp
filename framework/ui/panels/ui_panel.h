// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_panel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_compoundwidget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPanel : public FCompoundWidget
{
	F_CLASS_DECLARE(FPanel, FCompoundWidget);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFillPanel
// Description: A single child that fills the entire layout rect
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFillPanel : public FPanel
{
	F_CLASS_DECLARE(FFillPanel, FPanel);

public:
	// Set the child
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Arrange child
	virtual void OnArrange(FUIStyle*, FArrangedWidget&);

private:
	FSharedPtr<FWidget> m_Child;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMapPanel
// Description: Base class for all panels that maps a child to a
//				specific slot
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMapPanel : public FPanel
{
	F_CLASS_DECLARE(FMapPanel, FPanel);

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
// Description: Base class for all panels that prefer a linear
//				array of children
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FLinearPanel : public FPanel
{
	F_CLASS_DECLARE(FLinearPanel, FPanel);

public:
	// Adds a child
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);

protected:
	// Array of children
	FArray< FSharedPtr<FWidget> > m_Children;
};
