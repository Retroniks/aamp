// ----------------------------------------------------------------
// File: ui_selectablewidget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_selectablewidget.h"

FStringHash FSelectableWidget::m_SelectEvent		= "SelectableWidget:Select";
FStringHash FSelectableWidget::m_SelectUpEvent		= "SelectableWidget:SelectUp";
FStringHash FSelectableWidget::m_SelectDownEvent	= "SelectableWidget:SelectDown";
FStringHash FSelectableWidget::m_SelectLeftEvent	= "SelectableWidget:SelectLeft";
FStringHash FSelectableWidget::m_SelectRightEvent	= "SelectableWidget:SelectRight";
FStringHash FSelectableWidget::m_SelectFirstEvent	= "SelectableWidget:SelectFirst";
FStringHash FSelectableWidget::m_SelectLastEvent	= "SelectableWidget:SelectLast";
FStringHash FSelectableWidget::m_SelectRangeEvent	= "SelectableWidget:SelectRange";

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidget::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
		SelectFromMouseEvent(InputState);

	return false;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidget::OnMouseRelease(const FInputState&, int /*Button*/)
{
	return false;
}

// ----------------------------------------------------------------
// Function:	Select
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidget::Select(FWidgetSelectMode Mode)
{
	InvokeEvent(m_SelectEvent, new FWidgetEvent_Select(Mode));
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidget::OnKeyboardScanCode(const FInputState& InputState, const FInputEvent&, const FInputEventScanCode& ScanCode)
{
	if (ScanCode.IsPress())
	{
		const bool bMultiSelect = CheckMultiSelectModifier(InputState, true);
		const FWidgetSelectMode Mode = bMultiSelect ? F_WIDGET_SELECT_MODE_TOGGLE : F_WIDGET_SELECT_MODE_SET;

		if (ScanCode.GetScanCode() == F_INPUT_KEY_UP)
		{
			InvokeEvent(m_SelectUpEvent, new FWidgetEvent_Select(Mode));
			return true;
		}
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_DOWN)
		{
			InvokeEvent(m_SelectDownEvent, new FWidgetEvent_Select(Mode));
			return true;
		}
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_LEFT)
		{
			InvokeEvent(m_SelectLeftEvent, new FWidgetEvent_Select(Mode));
			return true;
		}
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_RIGHT)
		{
			InvokeEvent(m_SelectRightEvent, new FWidgetEvent_Select(Mode));
			return true;
		}
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_HOME)
		{
			InvokeEvent(m_SelectFirstEvent, new FWidgetEvent_Select(Mode));
			return true;
		}
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_END)
		{
			InvokeEvent(m_SelectLastEvent, new FWidgetEvent_Select(Mode));
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	PaintSelection
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidget::PaintSelection(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const bint bFocus = (PaintFlags & PAINTFLAG_FOCUSED);
	const bint bSelected = IsSelected();

	if (bSelected)
	{
		pCanvas->NewLayer();

		if (bFocus)
			pStyleSheet->PaintBrush(pCanvas, "Selection.Active", Rect);
		else if (!bFocus)
			pStyleSheet->PaintBrush(pCanvas, "Selection.Inactive", Rect);
	}
}

// ----------------------------------------------------------------
// Function:	SelectFromMouseEvent
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidget::SelectFromMouseEvent(const FInputState& InputState)
{
	if (CheckMultiSelectModifier(InputState, true))
	{
		FSharedPtr<FSelectableWidgetGroup> Group = FindParent<FSelectableWidgetGroup>();
		FSharedPtr<FSelectableWidget> From = Group->GetLastSelected();

		if (From)
		{
			FSharedPtr<FSelectableWidget> To = GetThis();

			// Select a range
			InvokeEvent(m_SelectRangeEvent, new FWidgetEvent_Select(From, To));
		}
	}
	else
	{
		// Select single
		const bool bMultiSelect = CheckMultiSelectModifier(InputState, false);
		const FWidgetSelectMode Mode = bMultiSelect ? F_WIDGET_SELECT_MODE_TOGGLE : F_WIDGET_SELECT_MODE_SET;

		Select(Mode);
	}
}

// ----------------------------------------------------------------
// Function:	SetSelectedFlag
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidget::SetSelectedFlag(bool bSelected)
{
	if (bSelected != m_bSelected)
	{
		m_bSelected = bSelected;
		Repaint();
	}
}

// ----------------------------------------------------------------
// Function:	Select
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidget::Select(FWidget* pWidget, FWidgetSelectMode Mode)
{
	if (pWidget->IsClass<FSelectableWidget>())
	{
		static_cast<FSelectableWidget*>(pWidget)->Select(Mode);
	}
}

// ----------------------------------------------------------------
// Function:	CheckMultiSelectModifier
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidget::CheckMultiSelectModifier(const FInputState& InputState, bool bSelectRange)
{
	if (bSelectRange)
		return InputState.IsDown(F_INPUT_KEY_LSHIFT) || InputState.IsDown(F_INPUT_KEY_RSHIFT);
	else
		return InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FSelectableWidgetGroup);

// ----------------------------------------------------------------
// Function:	FSelectableWidgetGroup
// Description:	N/A
// ----------------------------------------------------------------
FSelectableWidgetGroup::FSelectableWidgetGroup()
{
	m_EventHandler.Register(FSelectableWidget::m_SelectEvent, FDelegateFactory::Create<&LThisClass::Event_Select>(this));
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::Setup(const FPropertyMapStringKey& Properties)
{
	const char* ppSelectFlagStrings[] = { "multiselect", nullptr };

	if (!LSuperClass::Setup(Properties))
		return false;

	m_SelectEvent = Properties.ReturnPropertyValue<FString>("SelectEvent", "");
	Properties.ParseFlags("SelectFlags", ppSelectFlagStrings, m_SelectFlags, 0);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnDrag
// Description:	N/A
// ----------------------------------------------------------------
FArray<FSharedPtr<FWidget>> FSelectableWidgetGroup::OnDrag()
{
	FArray<FSharedPtr<FWidget>> Dragging;
	for (int i = 0; i < m_Selected.GetNum(); i++)
	{
		FSharedPtr<FSelectableWidget> Selectable = m_Selected[i].Lock();
		if (Selectable)
		{
			FSharedPtr<FWidget> Widget = Selectable->OnDragSelectable();
			if (Widget)
				Dragging.PushBack(Widget);
		}
	}
	return Dragging;
}

// ----------------------------------------------------------------
// Function:	SetMultiSelect
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::SetMultiSelect(bool bEnable)
{
	m_SelectFlags.Set(SELECTFLAG_MULTISELECT, bEnable);
}

// ----------------------------------------------------------------
// Function:	SelectNone
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::SelectNone(bool bInvokeEvent)
{
	FSharedPtr<FSelectableWidget> LastSelected;

	while (m_Selected.GetNum() > 0)
	{
		FSharedPtr<FSelectableWidget> Selected = m_Selected.PopBack().Lock();
		if (Selected)
		{
			LastSelected = Selected;
			Selected->SetSelectedFlag(false);
		}
	}

	// Sent event once for the last
	if (bInvokeEvent && m_SelectEvent.IsSet() && LastSelected)
		LastSelected->InvokeEvent(m_SelectEvent, new FWidgetEvent);
}

// ----------------------------------------------------------------
// Function:	Select
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::Select(const FSharedPtr<FSelectableWidget>& Widget, FWidgetSelectMode Mode, bool bSetFocus, bool bInvokeEvent)
{
	FUserInterface* pUI = GetUserInterface();

	if (!m_SelectFlags.IsSet(SELECTFLAG_MULTISELECT))
	{
		// Multi-select is disabled
		if (Mode == F_WIDGET_SELECT_MODE_ADD ||
			Mode == F_WIDGET_SELECT_MODE_TOGGLE ||
			Mode == F_WIDGET_SELECT_MODE_RANGE)
		{
			Mode = F_WIDGET_SELECT_MODE_SET;
		}
	}

	bool bAnyChanged = false;

	if (Mode == F_WIDGET_SELECT_MODE_SET)
	{
		// De-select previous
		while (m_Selected.IsNonEmpty())
		{
			FSharedPtr<FSelectableWidget> Selected = m_Selected.PopBack().Lock();
			if (Selected)
				Selected->SetSelectedFlag(false);

			bAnyChanged = true;
		}
	}

	if (Widget)
	{
		if (Widget->IsSelected() && (Mode == F_WIDGET_SELECT_MODE_TOGGLE || Mode == F_WIDGET_SELECT_MODE_REMOVE))
		{
			// Remove from selection
			m_Selected.Remove(Widget);
			Widget->SetSelectedFlag(false);
			Widget->OnDeselect(this);
		}
		else if ((!Widget->IsSelected() && (Mode == F_WIDGET_SELECT_MODE_TOGGLE || Mode == F_WIDGET_SELECT_MODE_ADD)) || Mode == F_WIDGET_SELECT_MODE_SET)
		{
			// Add to selection
			m_Selected.PushBack(Widget);
			Widget->SetSelectedFlag(true);
			Widget->OnSelect(this);
		}

		if (bSetFocus && pUI)
			pUI->SetFocusedWidget(Widget);

		bAnyChanged = true;
	}

	// Event
	if (bAnyChanged && bInvokeEvent && m_SelectEvent.IsSet())
		Widget->InvokeEvent(m_SelectEvent, new FWidgetEvent);

	// Safety check
#ifdef F_ENABLE_ASSERT
	for (int i = m_Selected.GetNum(); i--;)
	{
		FSharedPtr<FSelectableWidget> Selectable = m_Selected[i].Lock();
		if (Selectable)
		{
			F_ASSERT(Selectable->IsSelected());
		}
	}
#endif
}

// ----------------------------------------------------------------
// Function:	SelectFromUserData
// Description:	N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::SelectFromUserData(const FWeakPtr<FClass>& UserData, FWidgetSelectMode Mode, bool bSetFocus, bool bInvokeEvent)
{
	if (!SelectFromUserData(GetThis(), UserData, Mode, bSetFocus, bInvokeEvent))
		Select(nullptr, F_WIDGET_SELECT_MODE_SET, bSetFocus, bInvokeEvent);
}

// ----------------------------------------------------------------
// Function:	SelectFromUserData
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::SelectFromUserData(const FSharedPtr<FCompoundWidget>& Root, const FWeakPtr<FClass>& UserData, FWidgetSelectMode Mode, bool bSetFocus, bool bInvokeEvent)
{
	FArrayInplace< FSharedPtr<FWidget>, 16, true> Children;
	Root->GetChildren(Children);

	for (int i = 0; i < Children.GetNum(); i++)
	{
		if (Children[i]->IsClass<FSelectableWidget>())
		{
			FSharedPtr<FSelectableWidget> SelectableChild = Children[i];
			if (SelectableChild->GetUserData() == UserData)
			{
				Select(SelectableChild, Mode, bSetFocus, bInvokeEvent);
				return true;
			}
		}

		// Recurse
		if (Children[i]->IsClass<FCompoundWidget>())
		{
			if (SelectFromUserData(Children[i], UserData, Mode, bSetFocus, bInvokeEvent))
				return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetFirstSelected
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FSelectableWidget> FSelectableWidgetGroup::GetFirstSelected() const
{
	for (int i = 0; i < m_Selected.GetNum(); i++)
	{
		FSharedPtr<FSelectableWidget> Selectable = m_Selected[i].Lock();
		if (Selectable)
			return Selectable;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetLastSelected
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FSelectableWidget> FSelectableWidgetGroup::GetLastSelected() const
{
	for (int i = m_Selected.GetNum() - 1; i >= 0; i--)
	{
		FSharedPtr<FSelectableWidget> Selectable = m_Selected[i].Lock();
		if (Selectable)
			return Selectable;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetAllSelected
// Description:	N/A
// ----------------------------------------------------------------
FArray<FSharedPtr<FSelectableWidget>> FSelectableWidgetGroup::GetAllSelected() const
{
	FArray<FSharedPtr<FSelectableWidget>> AllSelected;
	AllSelected.Reserve(m_Selected.GetNum());

	for (int i = 0; i < m_Selected.GetNum(); i++)
	{
		FSharedPtr<FSelectableWidget> Selected = m_Selected[i].Lock();
		if (Selected)
			AllSelected.PushBack(Selected);
	}

	return AllSelected;
}

// ----------------------------------------------------------------
// Function:	Event_Select
// Description:	N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::Event_Select(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	Select(SelectEvent->GetSource(), SelectEvent->GetMode(), true, true);

	return true;
}
