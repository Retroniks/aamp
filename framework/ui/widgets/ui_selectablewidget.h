// ----------------------------------------------------------------
// File: ui_selectablewidget.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/layouts/ui_filllayout.h>

enum FWidgetSelectMode
{
	F_WIDGET_SELECT_MODE_SET,		// Set selection to a single widget
	F_WIDGET_SELECT_MODE_MULTI,		// Toggles selection state (allows both add and remove)
	F_WIDGET_SELECT_MODE_RANGE,		// Select a range of widgets (in lists)
	F_WIDGET_SELECT_MODE_REMOVE,	// Remove from selection group
};

// ----------------------------------------------------------------
// Class:		FWidgetEvent_Select
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEvent_Select : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Select, FWidgetEvent);

public:
	FWidgetEvent_Select(FWidgetSelectMode Mode) : m_Mode(Mode) { F_ASSERT(Mode != F_WIDGET_SELECT_MODE_RANGE); }
	FWidgetEvent_Select(const FSharedPtr<FWidget>& SelectFrom, const FSharedPtr<FWidget>& SelectTo) : m_SelectFrom(SelectFrom), m_SelectTo(SelectTo), m_Mode(F_WIDGET_SELECT_MODE_RANGE) { }

	// Returns the selection mode
	FWidgetSelectMode GetMode() const { return m_Mode; }
	// In a ranged selection this is the start widget
	FSharedPtr<FWidget> GetSelectFrom() const { F_ASSERT(m_Mode == F_WIDGET_SELECT_MODE_RANGE); return m_SelectFrom; }
	// In a ranged selection this is the end widget
	FSharedPtr<FWidget> GetSelectTo() const { F_ASSERT(m_Mode == F_WIDGET_SELECT_MODE_RANGE); return m_SelectTo; }

private:
	FSharedPtr<FWidget> m_SelectFrom;
	FSharedPtr<FWidget> m_SelectTo;
	FWidgetSelectMode m_Mode;
};

// ----------------------------------------------------------------
// Class:		FSelectableWidget
// Description: N/A
// ----------------------------------------------------------------
class FSelectableWidget : public FWidget
{
	F_CLASS_DECLARE(FSelectableWidget, FWidget);

	friend class FSelectableWidgetGroup;

public:
	FSelectableWidget() : m_bSelected(false), m_bSelectOnMouseRelease(false) { }
	~FSelectableWidget() { }

	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	// Scancode event
	virtual void OnKeyboardScanCode(const FArrangedWidget&, const FInputState&, const FInputEvent&, const FInputEventScanCode&);
	// Called when begin dragging
	virtual FSharedPtr<FWidget> OnDragSelectable() { return FSharedPtr<FWidget>(); }

	// Selects this widget
	void Select(FUserInterface*, FWidgetSelectMode);
	// Returns true if selected
	bool IsSelected() const { return m_bSelected; }

	// Set user data
	void SetUserData(const FWeakPtr<FClass>& UserData) { m_UserData = UserData; }
	// Get user data
	const FWeakPtr<FClass>& GetUserData() const { return m_UserData; }

	// Selects this widget
	static void Select(FUserInterface*, FWidget*, FWidgetSelectMode);
	// Returns true if multi-select is considered on
	static bool CheckMultiSelectModifier(const FInputState&, bool bSelectRange);

	// Select event name
	static FStringHash m_SelectEvent;
	// Select up event name
	static FStringHash m_SelectUpEvent;
	// Select down event name
	static FStringHash m_SelectDownEvent;
	// Select left event name
	static FStringHash m_SelectLeftEvent;
	// Select right event name
	static FStringHash m_SelectRightEvent;
	// Select range event name
	static FStringHash m_SelectRangeEvent;

protected:
	// Paint selection
	void PaintSelection(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Use by mouse click and release events
	void SelectFromMouseEvent(const FArrangedWidget&, const FInputState&);
	// Sets the selected status flag
	void SetSelectedFlag(bool bSelected) { m_bSelected = bSelected; }

private:
	FWeakPtr<FClass> m_UserData;
	bool m_bSelectOnMouseRelease;
	bool m_bSelected;
};

// ----------------------------------------------------------------
// Class:		FSelectableWidgetGroup
// Description: N/A
// ----------------------------------------------------------------
class FSelectableWidgetGroup : public FFillLayout
{
	F_CLASS_DECLARE(FSelectableWidgetGroup, FFillLayout);

	enum LSelectFlags
	{
		SELECTFLAG_MULTISELECT = F_BIT(0),	// Can multi-select in this group
	};

public:
	FSelectableWidgetGroup();
	~FSelectableWidgetGroup() { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Update
	virtual void OnUpdate(const FArrangedWidget& ArrangedWidget, const FStepInfo&) { m_pArrangedWidget = &ArrangedWidget; }
	// Called when begin dragging
	virtual FArray<FSharedPtr<FWidget>> OnDrag();
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Set selected widget
	void Select(const FSharedPtr<FSelectableWidget>& Widget, FWidgetSelectMode Mode, bool bInvokeEvent);
	// Set selected widget from user data
	void SelectFromUserData(const FWeakPtr<FClass>& UserData, FWidgetSelectMode Mode, bool bInvokeEvent);
	// Returns the first selected widget
	FSharedPtr<FSelectableWidget> GetFirstSelected() const;
	// Returns the all selected widgets
	FArray<FSharedPtr<FSelectableWidget>> GetAllSelected() const;

private:
	// Set selected widget from user data. Returns true on success
	bool SelectFromUserData(const FSharedPtr<FCompoundWidget>& Root, const FWeakPtr<FClass>& UserData, FWidgetSelectMode Mode, bool bInvokeEvent);
	// Called when a child widget is selected
	bool Event_Select(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event);

private:
	FArrangedWidget const* m_pArrangedWidget;
	FArray<FWeakPtr<FSelectableWidget>> m_Selected;
	FFlagField<LSelectFlags> m_SelectFlags;
	FWidgetEventHandler m_EventHandler;
	FStringHash m_SelectEvent;
};
