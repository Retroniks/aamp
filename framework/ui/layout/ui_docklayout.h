// ----------------------------------------------------------------
// File: ui_docklayout.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FDockLayout
// Description:	N/A
// ----------------------------------------------------------------
class FDockLayout : public FCompoundWidget
{
	F_CLASS_DECLARE(FDockLayout, FCompoundWidget);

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

	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Paint divider strips
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Called when a mouse button is clicked
	virtual bool OnMouseClick(const FInputState& InputState, int Button) override;
	// Called when a mouse button is released
	virtual bool OnMouseRelease(const FInputState& InputState, int Button) override;
	// Called when the mouse moves
	virtual bool OnMouseMove(const FInputState& InputState) override;
	// Adds a child from a declaration
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const override { rArray = m_Children; }

	// Adds a child using the specified dock type
	void AddChild(const FSharedPtr<FWidget>& Widget, LDock Dock);

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the divider thickness in pixels derived from the brush dimensions
	int GetDividerThickness(LDock Dock, const FStyleSheet* pStyleSheet) const;

private:

	FArray<LDock> m_ChildrenDock;
	FArray<FSharedPtr<FWidget>> m_Children;
	FArray<int> m_ChildrenOverrideSize;
	FArray<FCanvasRect> m_SeparatorRects;
	FArray<int> m_ChildrenBasePos;

	bool m_bDraggable = false;
	bool m_bDragging = false;
	int m_iDraggingChild = -1;
};
