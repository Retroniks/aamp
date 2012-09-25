// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_treewidget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/time/time.h>
#include <framework/base/adt/set.h>
#include <framework/ui/ui_compoundwidget.h>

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

	// Clear
	void Clear();
	// Adds a child
	void AddChild(const FSharedPtr<FWidget>& Widget);
	// Set widget to wrap
	void SetWidget(const FSharedPtr<FWidget>& Widget) { m_Widget = Widget; }
	// Set collapsed flag
	void SetCollapsed(bool bCollapsed) { m_State->SetState(bCollapsed ?  FTreeWidgetState::STATE_COLLAPSED : FTreeWidgetState::STATE_EXPANDED); }
	// Returns true if collapsed, otherwise false
	bool IsCollapsed() const { return m_State->GetState() == FTreeWidgetState::STATE_COLLAPSED; }
	// Returns the wrapped widget
	const FSharedPtr<FWidget>& GetWidget() const { return m_Widget; }

private:
	// Wrapped widget
	FSharedPtr<FWidget> m_Widget;
	// Child tree widgets
	FArray< FSharedPtr<FWidget> > m_Children;
	// Expanded / Collapsed state
	FSharedPtr<FTreeWidgetState> m_State;
};
