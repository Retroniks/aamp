// ----------------------------------------------------------------
// File: ui_docklayout.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layouts/ui_layout.h>

// ----------------------------------------------------------------
// Class:		FDockLayout
// Description: N/A
// ----------------------------------------------------------------
class FDockLayout : public FLayout
{
	F_CLASS_DECLARE(FDockLayout, FLayout);

public:
	enum LDock
	{
		DOCK_TOP,
		DOCK_LEFT,
		DOCK_RIGHT,
		DOCK_BOTTOM,
		DOCK_FILL,
		DOCK_UNASSIGNED,
	};

	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Adds a child from a declaration
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const { rArray = m_Children; }

	// Adds a child using the specified dock type
	void AddChild(const FSharedPtr<FWidget>& Widget, LDock Dock);

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	FArrayPOD<LDock> m_ChildrenDock;
	FArray< FSharedPtr<FWidget> > m_Children;
};
