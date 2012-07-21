// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_dockpanel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/panels/ui_panel.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FDockPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FDockPanel : public FPanel
{
	F_CLASS_DECLARE(FDockPanel, FPanel);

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
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Adds a child from a declaration
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const { rArray = m_Children; }

	// Adds a child using the specified dock type
	void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, LDock Dock);

protected:
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

private:
	FArrayPOD<LDock> m_ChildrenDock;
	FArray< FSharedPtr<FWidget> > m_Children;
};
