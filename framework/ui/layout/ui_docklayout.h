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
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const override;
	// Saves dock state for persistence
	virtual void SaveUserSettings(FPropertyMapStringKey& rSettings) const override;

	// Adds a child using the specified dock type
	void AddChild(const FSharedPtr<FWidget>& Widget, LDock Dock);
	// Called after children are painted
	virtual void OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the divider thickness in pixels derived from the brush dimensions
	int GetDividerThickness(LDock Dock, const FStyleSheet* pStyleSheet) const;
	// Returns the dock zone for a mouse position within the layout
	LDock GetDockDropZone(const ivec2& MousePosition) const;
	// Returns the rect for a dock drop zone
	FCanvasRect GetDockDropZoneRect(LDock Zone) const;
	// Swaps or assigns panel dock positions
	void PerformReDock(int iSource, LDock TargetDock);
	// Swaps child data at two indices
	void SwapChildren(int iA, int iB);

private:
	struct LChild
	{
		FSharedPtr<FWidget> m_Widget;
		FSharedPtr<FWidget> m_DockHandle;
		FCanvasRect m_SeparatorRect;
		FCanvasRect m_DragHandleRect;
		FStringHash m_Name;
		LDock m_Dock = DOCK_UNASSIGNED;
		int m_OverrideSize = -1;
		int m_iOrder = -1;
		int m_BasePosition = 0;
	};

	FArray<LChild> m_Children;
	FPropertyMapStringKey m_DockMap;
	FPropertyMapStringKey m_SizeMap;
	FPropertyMapStringKey m_OrderMap;

	ivec2 m_DockDragStartPos;
	LDock m_DockDragTargetZone = DOCK_UNASSIGNED;
	int m_DockHandleHeight = 0;
	int m_iDockDragSource = -1;
	int m_iResizeDraggingChild = -1;
	bool m_bResizable = false;
	bool m_bResizeDragging = false;
	bool m_bDockable = false;
	bool m_bDockDragArmed = false;
	bool m_bDockDragging = false;
};
