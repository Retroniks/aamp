// ----------------------------------------------------------------
// File: ui_stacklayout.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/flagfield.h>
#include <framework/ui/widget/ui_scrollbar.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

// ----------------------------------------------------------------
// Class:		FStackLayout
// Description: N/A
// ----------------------------------------------------------------
class FStackLayout : public FCompoundWidgetLinear
{
	F_CLASS_DECLARE(FStackLayout, FCompoundWidgetLinear);

public:
	FStackLayout();
	~FStackLayout() { }

	// Construct stack layout
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Update scrolling
	virtual void OnUpdate(const FStepInfo&) override;
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Called when dragging something over this widget
	virtual bool OnDragOver(const FInputState&) override;
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(const FInputState&, int Delta) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }
	// Calculate desired stack size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	// Set an optional scrollbar
	void SetScrollBar(const FSharedPtr<FScrollBar>& ScrollBar) { m_ScrollBar = ScrollBar; }
	// Set same height optimization on/off
	void SetSameHeightOptimization(bool bSameHeightOptimization) { m_bSameHeightOptimization = bSameHeightOptimization; }

	// Scroll to item
	void ScrollTo(int iItem);
	// Scroll to item
	void ScrollTo(const FSharedPtr<FWidget>& Widget);

private:
	// Event sent by FSelectableWidget
	bool Event_SelectUp(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectDown(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectFirst(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectLast(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectRange(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Optional scroll bar
	FSharedPtr<FScrollBar> m_ScrollBar;
	// Item to scroll to during next OnArrange if != -1
	int m_iScrollTo;
	// Assumes that all children have the same height. This considerably OnArrange for large stacks
	bool m_bSameHeightOptimization;
	// Keep the scroll window at the end when adding new children
	bool m_bKeepScrollWindowAtEnd;
};
