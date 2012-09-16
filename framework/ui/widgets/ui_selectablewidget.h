// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_selectablewidget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/layouts/ui_layout.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSelectableWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSelectableWidget : public FWidget
{
	F_CLASS_DECLARE(FSelectableWidget, FWidget);

public:
	FSelectableWidget() : m_bSelected(false) { }
	~FSelectableWidget() { }

	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

	// Sets the selected status
	void SetSelected(bool bSelected) { m_bSelected = bSelected; }
	// Returns true if selected
	bool IsSelected() const { return m_bSelected; }

	// Set user data
	void SetUserData(const FWeakPtr<FClass>& UserData) { m_UserData = UserData; }
	// Get user data
	const FWeakPtr<FClass>& GetUserData() const { return m_UserData; }

private:
	FWeakPtr<FClass> m_UserData;
	bool m_bSelected;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSelectableWidgetState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSelectableWidgetState : public FFillLayout
{
	F_CLASS_DECLARE(FSelectableWidgetState, FFillLayout);

public:
	FSelectableWidgetState();
	~FSelectableWidgetState() { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Update
	virtual void OnUpdate(const FArrangedWidget& ArrangedWidget, const FStepInfo&) { m_pArrangedWidget = &ArrangedWidget; }
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Set selected widget
	void SetSelected(const FSharedPtr<FSelectableWidget>& Widget, bool bInvokeEvent);
	// Set selected widget from user data
	void SetSelectedFromUserData(const FWeakPtr<FClass>& UserData, bool bInvokeEvent);
	// Returns the currently selected widget
	FSharedPtr<FSelectableWidget> GetSelected() const { return m_Selected.Lock(); }

private:
	// Set selected widget from user data. Returns true on success
	bool SetSelectedFromUserData(const FSharedPtr<FCompoundWidget>& Root, const FWeakPtr<FClass>& UserData, bool bInvokeEvent);
	// Called when a child widget is selected
	void OnSelectEvent(const FSharedPtr<FWidgetEvent>& Event);

private:
	FArrangedWidget const* m_pArrangedWidget;
	FWeakPtr<FSelectableWidget> m_Selected;
	FWidgetEventHandler m_EventHandler;
	FStringHash m_SelectEvent;
};
