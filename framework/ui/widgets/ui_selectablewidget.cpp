// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_selectablewidget.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/input/inputdrv.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_selectablewidget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSelectableWidget::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	Select(ArrangedWidget);

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Select
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSelectableWidget::Select(const FArrangedWidget& ArrangedWidget)
{
	ArrangedWidget.InvokeEvent("SelectableWidget:Select", FNew FWidgetEvent(ArrangedWidget));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnKeyboardScanCode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSelectableWidget::OnKeyboardScanCode(const FArrangedWidget& ArrangedWidget, const FInputState&, const FInputEvent&, const FInputEventScanCode& ScanCode)
{
	if (IsSelected() && ScanCode.IsPress())
	{
		if (ScanCode.GetScanCode() == F_INPUT_KEY_UP)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectUp", FNew FWidgetEvent(ArrangedWidget));
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_DOWN)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectDown", FNew FWidgetEvent(ArrangedWidget));
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_LEFT)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectLeft", FNew FWidgetEvent(ArrangedWidget));
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_RIGHT)
			ArrangedWidget.InvokeEvent("SelectableWidget:SelectRight", FNew FWidgetEvent(ArrangedWidget));
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintSelection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

F_CLASS_REGISTER(FSelectableWidgetState);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSelectableWidgetState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSelectableWidgetState::FSelectableWidgetState()
{
	m_pArrangedWidget = nullptr;
	m_Flags.Add(FWidget::FLAG_UPDATE);
	m_EventHandler.Register("SelectableWidget:Select", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::OnSelectEvent>(this));
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSelectableWidgetState::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_SelectEvent = Properties.GetValue<FString>("SELECTEVENT", "");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSelected
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSelectableWidgetState::SetSelected(const FSharedPtr<FSelectableWidget>& Widget, bool bInvokeEvent)
{
	// Deselect previous
	FSharedPtr<FSelectableWidget> PreviouslySelected = m_Selected.Lock();
	if (PreviouslySelected)
		PreviouslySelected->SetSelectedFlag(false);

	// Select current
	m_Selected = Widget;

	if (Widget)
	{
		FUserInterface* pUI = m_pArrangedWidget->GetUserInterface();

		Widget->SetSelectedFlag(true);

		pUI->SetFocusedWidget(Widget);		

		// Event
		if (bInvokeEvent)
			m_pArrangedWidget->InvokeEvent(m_SelectEvent, FNew FWidgetEvent(*m_pArrangedWidget->Find(Widget)));
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSelectedFromUserData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSelectableWidgetState::SetSelectedFromUserData(const FWeakPtr<FClass>& UserData, bool bInvokeEvent)
{
	if (!SetSelectedFromUserData(GetThis(), UserData, bInvokeEvent))
		SetSelected(FSharedPtr<FSelectableWidget>(), bInvokeEvent);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSelectedFromUserData
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSelectableWidgetState::SetSelectedFromUserData(const FSharedPtr<FCompoundWidget>& Root, const FWeakPtr<FClass>& UserData, bool bInvokeEvent)
{
	FArrayInplace< FSharedPtr<FWidget>, 16> Children;
	Root->GetChildren(Children);

	for (int i = 0; i < Children.GetLength(); i++)
	{
		if (Children[i]->IsClass<FSelectableWidget>())
		{
			FSharedPtr<FSelectableWidget> SelectableChild = Children[i];
			if (SelectableChild->GetUserData() == UserData)
			{
				SetSelected(SelectableChild, bInvokeEvent);
				return true;
			}
		}

		// Recurse
		if (Children[i]->IsClass<FCompoundWidget>())
		{
			if (SetSelectedFromUserData(Children[i], UserData, bInvokeEvent))
				return true;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnSelectEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSelectableWidgetState::OnSelectEvent(const FSharedPtr<FWidgetEvent>& Event)
{
	SetSelected(Event->GetSource(), true);
}
