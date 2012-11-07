// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_treewidget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/time/time.h>
#include <framework/base/adt/set.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTreeWidgetState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTreeWidgetState : public FWidget
{
	F_CLASS_DECLARE(FTreeWidgetState, FWidget);

public:
	enum LState
	{
		STATE_EXPANDED,		// Tree is expanded
		STATE_COLLAPSED,	// Tree is collapsed
	};

	FTreeWidgetState() : m_State(STATE_COLLAPSED), m_ChangedTime(F_TIME_BEGIN) { }
	~FTreeWidgetState() { }

	// Paint button
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

	// Set state
	void SetState(LState State) { m_State = State; }
	// Get state
	LState GetState() const { return m_State; }
	// Returns the time since the state was last changed
	FTime GetTimeSinceStateChange() const { return (FTime)m_ChangedTime; }

private:
	LState m_State;
	FTimestamp m_ChangedTime;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTreeWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTreeWidget : public FCompoundWidget
{
	F_CLASS_DECLARE(FTreeWidget, FCompoundWidget);

public:
	FTreeWidget();
	~FTreeWidget() { }

	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Adds a child widget
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey&);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const;
	// Computes the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Clear
	void Clear();
	// Adds a child
	void AddChild(const FSharedPtr<FWidget>& Widget);
	// Set root widget
	void SetRootWidget(const FSharedPtr<FWidget>& Widget) { m_RootWidget = Widget; }
	// Set collapsed flag
	void SetCollapsed(bool bCollapsed) { m_State->SetState(bCollapsed ?  FTreeWidgetState::STATE_COLLAPSED : FTreeWidgetState::STATE_EXPANDED); }
	// Returns true if expanded, otherwise false
	bool IsExpanded() const { return m_State->GetState() == FTreeWidgetState::STATE_EXPANDED; }
	// Returns true if collapsed, otherwise false
	bool IsCollapsed() const { return m_State->GetState() == FTreeWidgetState::STATE_COLLAPSED; }
	// Returns the root widget
	const FSharedPtr<FWidget>& GetRootWidget() const { return m_RootWidget; }
	// Returns a flattened list of all expanded children
	void GetFlattenedList(FArray< FSharedPtr<FWidget> >& rList);

private:
	// Event sent by FSelectableWidget
	bool Event_SelectUp(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectDown(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectLeft(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectRight(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Wrapped widget
	FSharedPtr<FWidget> m_RootWidget;
	// Child tree widgets
	FArray< FSharedPtr<FWidget> > m_Children;
	// Expanded / Collapsed state
	FSharedPtr<FTreeWidgetState> m_State;
};
