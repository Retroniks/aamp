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
// Class:		FWidgetEvent_Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEvent_Select : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Select, FWidgetEvent);

public:
	FWidgetEvent_Select(const FSharedPtr<FWidget>& Widget) : m_Widget(Widget) { }

	// Returns the widget to be selected
	FSharedPtr<FWidget> GetWidget() const { return m_Widget; }

private:
	FSharedPtr<FWidget> m_Widget;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSelectableWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSelectableWidget : public FWidget
{
	F_CLASS_DECLARE(FSelectableWidget, FWidget);

	friend class FSelectableWidgetState;

public:
	FSelectableWidget() : m_bSelected(false) { }
	~FSelectableWidget() { }

	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Scancode event
	virtual void OnKeyboardScanCode(const FArrangedWidget&, const FInputState&, const FInputEvent&, const FInputEventScanCode&);

	// Selects the specified widget
	void Select(const FArrangedWidget& Sender);

	// Returns true if selected
	bool IsSelected() const { return m_bSelected; }

	// Set user data
	void SetUserData(const FWeakPtr<FClass>& UserData) { m_UserData = UserData; }
	// Get user data
	const FWeakPtr<FClass>& GetUserData() const { return m_UserData; }

protected:
	// Paint selection
	void PaintSelection(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Sets the selected status flag
	void SetSelectedFlag(bool bSelected) { m_bSelected = bSelected; }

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
	bool Event_Select(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>& Event);

private:
	FArrangedWidget const* m_pArrangedWidget;
	FWeakPtr<FSelectableWidget> m_Selected;
	FWidgetEventHandler m_EventHandler;
	FStringHash m_SelectEvent;
};
