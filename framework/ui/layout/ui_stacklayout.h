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

	enum LStackLayoutFlag
	{
		STACKLAYOUTFLAG_ASSUME_SAME_HEIGHT = F_BIT(0), // When this flag is set the height of all items is assumed to be identical. Used as an optimization
	};

public:
	FStackLayout();
	~FStackLayout() { }

	// Construct stack layout
	virtual bool Construct(const FPropertyTreeStringKey&) override;
	// Update scrolling
	virtual void OnUpdate(const FStepInfo&) override;
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;
	// Called when dragging something over this widget
	virtual bool OnDragOver(const FInputState&) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }
	// Calculate desired stack size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	// Set an optional scrollbar
	void SetScrollBar(const FSharedPtr<FScrollBar>& ScrollBar) { m_ScrollBar = ScrollBar; }

private:
	// Scroll to the specified item
	void ScrollToItem(const FSharedPtr<FWidget>&);
	// Event sent by FSelectableWidget
	bool Event_SelectUp(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectDown(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	bool Event_SelectRange(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	FWidgetEventHandler m_EventHandler;
	FSharedPtr<FScrollBar> m_ScrollBar;
	FFlagField<LStackLayoutFlag> m_StackLayoutFlags;
};
