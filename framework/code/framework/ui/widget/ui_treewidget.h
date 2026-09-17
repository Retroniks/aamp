// ----------------------------------------------------------------
// File: ui_treewidget.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/base/system/system.h>
#include <framework/base/container/uniquearray.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

class FTreeWidget;

// ----------------------------------------------------------------
// Class:		FTreeWidgetState
// Description:	N/A
// ----------------------------------------------------------------
class FTreeWidgetState : public FWidget
{
	F_CLASS_DECLARE(FTreeWidgetState, FWidget);

public:
	FTreeWidgetState() : m_pTreeWidget(nullptr), m_ChangedTimestamp(), m_bExpanded(false) { }
	~FTreeWidgetState() { }

	// Paint button
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;

	// Set owner
	void SetTreeWidget(FTreeWidget* pTreeWidget) { m_pTreeWidget = pTreeWidget; }
	// Set expanded flag
	void SetExpanded(bool bExpanded, bool bAnimate);
	// Returns true if expanded, otherwise false
	bool IsExpanded() const { return m_bExpanded; }
	// Returns the time since the state was last changed
	FDuration GetTimeSinceStateChange() const { return FPlatform::GetMonotonicTime() - m_ChangedTimestamp; }

private:
	FTreeWidget* m_pTreeWidget;
	FTime m_ChangedTimestamp;
	bool m_bExpanded;
};

// ----------------------------------------------------------------
// Class:		FTreeWidget
// Description:	N/A
// ----------------------------------------------------------------
class FTreeWidget : public FCompoundWidget
{
	F_CLASS_DECLARE(FTreeWidget, FCompoundWidget);

public:
	// Construct widget
	virtual void Construct() override;
	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDoubleClick(const FInputState& InputState, int Button) override;
	// Adds a child widget
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey&) override;
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const override;
	// Computes the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Clear
	void Clear();
	// Adds a child
	void AddChild(const FSharedPtr<FWidget>& Widget);
	// Expand from root to the specified widget. Returns true if successful
	bool ExpandTo(const FSharedPtr<FWidget>& Widget);
	// Deselect all children
	void DeselectChildren();

	// Set root widget
	void SetRootWidget(const FSharedPtr<FWidget>& Widget);
	// Set expanded flag
	void SetExpanded(bool bExpanded, bool bAnimate) { m_State->SetExpanded(bExpanded, bAnimate); }
	// Returns true if expanded, otherwise false
	bool IsExpanded() const { return m_State->IsExpanded(); }
	// Returns the root widget
	const FSharedPtr<FWidget>& GetRootWidget() const { return m_RootWidget; }
	// Returns a flattened list of all expanded children
	void GetFlattenedArray(FArray<FSharedPtr<FWidget>>& rList);
	// Returns the number of children
	int GetNumChildren() const { return m_Children.GetNum(); }

private:
	// Returns current animation time for expand/collapse
	float32 GetAnimTime(const FStyleSheet* pStyleSheet) const;

	// Event sent by FSelectableWidget
	bool Event_SelectUp(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectDown(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectLeft(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectRight(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectRange(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Wrapped widget
	FSharedPtr<FWidget> m_RootWidget;
	// Child tree widgets
	FArray<FSharedPtr<FWidget>> m_Children;
	// Expanded / Collapsed state
	FSharedPtr<FTreeWidgetState> m_State;
};
