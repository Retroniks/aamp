// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_treewidget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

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

	FTreeWidgetState() : m_State(STATE_COLLAPSED) { }
	~FTreeWidgetState() { }

	// Paint button
	virtual void OnPaint(FUIStyle*, FCanvas*, const FCanvasRect&, int PaintFlags);
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

	// Set state
	void SetState(LState State) { m_State = State; }
	// Get state
	LState GetState() const { return m_State; }

private:
	LState m_State;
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
	virtual void OnArrange(FUIStyle*, FArrangedWidget&);
	// Adds a child widget
	virtual void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey&);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const { rChildren = m_Children; }
	// Computes the desired size
	virtual ivec2 GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

	// Set widget to wrap
	void SetWidget(const FSharedPtr<FWidget>& Widget) { m_Widget = Widget; }
	// Set collapsed flag
	void SetCollapsed(bool bCollapsed) { m_State->SetState(bCollapsed ?  FTreeWidgetState::STATE_COLLAPSED : FTreeWidgetState::STATE_EXPANDED); }

private:
	// Wrapped widget
	FSharedPtr<FWidget> m_Widget;
	// Child tree widgets
	FArray< FSharedPtr<FWidget> > m_Children;
	// Expanded / Collapsed state
	FSharedPtr<FTreeWidgetState> m_State;
};
