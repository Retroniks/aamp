// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stacklayout.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/flagfield.h>
#include <framework/ui/ui_event.h>
#include <framework/ui/layouts/ui_layout.h>

class FScrollBar;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStackLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStackLayout : public FLinearLayout
{
	F_CLASS_DECLARE(FStackLayout, FLinearLayout);

	enum LStackLayoutFlag
	{
		STACKLAYOUTFLAG_ASSUME_SAME_HEIGHT = F_BIT(0), // When this flag is set the height of all items is assumed to be identical. Used as an optimization
	};

public:
	FStackLayout();
	~FStackLayout() { }

	// Construct stack layout
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Update scrolling
	virtual void OnUpdate(const FArrangedWidget&, const FStepInfo&);
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Set an optional scrollbar
	void SetScrollBar(const FSharedPtr<FScrollBar>& ScrollBar) { m_ScrollBar = ScrollBar; }

private:
	// Event sent by FSelectableWidget
	void Event_SelectUp(const FSharedPtr<FWidgetEvent>&);
	// Event sent by FSelectableWidget
	void Event_SelectDown(const FSharedPtr<FWidgetEvent>&);

private:
	FWidgetEventHandler m_EventHandler;
	FSharedPtr<FScrollBar> m_ScrollBar;
	FFlagField<LStackLayoutFlag> m_StackLayoutFlags;
};
