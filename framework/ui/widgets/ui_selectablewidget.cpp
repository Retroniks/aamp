// ----------------------------------------------------------------
// File: ui_selectablewidget.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_selectablewidget.h"

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FSelectableWidget::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	Select(ArrangedWidget);

	return false;
}

// ----------------------------------------------------------------
// Function:	Select
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidget::Select(const FArrangedWidget& Activator)
{
	Activator.InvokeEvent("SelectableWidget:Select", FNew FWidgetEvent_Select(GetThis()));
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidget::OnKeyboardScanCode(const FArrangedWidget& ArrangedWidget, const FInputState&, const FInputEvent&, const FInputEventScanCode& ScanCode)
{
	if (IsSelected() && ScanCode.IsPress())
	{
		if (ScanCode.GetScanCode() == F_INPUT_KEY_UP)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectUp", FNew FWidgetEvent);
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_DOWN)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectDown", FNew FWidgetEvent);
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_LEFT)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectLeft", FNew FWidgetEvent);
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_RIGHT)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectRight", FNew FWidgetEvent);
	}
}

// ----------------------------------------------------------------
// Function:	PaintSelection
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidget::PaintSelection(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	bint bFocus = (PaintFlags & PAINTFLAG_FOCUSED);
	bint bSelected = IsSelected();

	if (bSelected && bFocus)
		pStyleSheet->PaintBrush(pCanvas, "SELECTION.ACTIVE", Rect);
	else if (bSelected && !bFocus)
		pStyleSheet->PaintBrush(pCanvas, "SELECTION.INACTIVE", Rect);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FSelectableWidgetGroup);

// ----------------------------------------------------------------
// Function:	FSelectableWidgetGroup
// Description: N/A
// ----------------------------------------------------------------
FSelectableWidgetGroup::FSelectableWidgetGroup()
{
	m_pArrangedWidget = nullptr;
	m_Flags.Add(FWidget::FLAG_UPDATE);
	m_EventHandler.Register("SelectableWidget:Select", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_Select>(this));
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_SelectEvent = Properties.GetValue<FString>("SELECTEVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	Select
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::Select(const FSharedPtr<FSelectableWidget>& Widget, bool bInvokeEvent)
{
	// De-select previous
	FSharedPtr<FSelectableWidget> PreviouslySelected = m_Selected.Lock();
	if (PreviouslySelected)
		PreviouslySelected->SetSelectedFlag(false);

	// Select current
	m_Selected = Widget;

	if (Widget)
	{
		Widget->SetSelectedFlag(true);

		if (m_pArrangedWidget)
		{
			FUserInterface* pUI = m_pArrangedWidget->GetUserInterface();

			pUI->SetFocusedWidget(Widget);

			// Event
			if (bInvokeEvent && m_SelectEvent)
				m_pArrangedWidget->Find(Widget)->InvokeEvent(m_SelectEvent, FNew FWidgetEvent);
		}
	}
}

// ----------------------------------------------------------------
// Function:	SelectFromUserData
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::SelectFromUserData(const FWeakPtr<FClass>& UserData, bool bInvokeEvent)
{
	if (!SelectFromUserData(GetThis(), UserData, bInvokeEvent))
		Select(FSharedPtr<FSelectableWidget>(), bInvokeEvent);
}

// ----------------------------------------------------------------
// Function:	SelectFromUserData
// Description: N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::SelectFromUserData(const FSharedPtr<FCompoundWidget>& Root, const FWeakPtr<FClass>& UserData, bool bInvokeEvent)
{
	FArrayInplace< FSharedPtr<FWidget>, 16> Children(true);
	Root->GetChildren(Children);

	for (int i = 0; i < Children.GetLength(); i++)
	{
		if (Children[i]->IsClass<FSelectableWidget>())
		{
			FSharedPtr<FSelectableWidget> SelectableChild = Children[i];
			if (SelectableChild->GetUserData() == UserData)
			{
				Select(SelectableChild, bInvokeEvent);
				return true;
			}
		}

		// Recurse
		if (Children[i]->IsClass<FCompoundWidget>())
		{
			if (SelectFromUserData(Children[i], UserData, bInvokeEvent))
				return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_Select
// Description: N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::Event_Select(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	Select(SelectEvent->GetWidget(), true);

	return true;
}
