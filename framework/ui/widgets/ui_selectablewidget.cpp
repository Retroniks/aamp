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
bool FSelectableWidget::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState& InputState, int Button)
{
	const bool bCtrlDown = InputState.IsDown(F_INPUT_KEY_LCTRL) || InputState.IsDown(F_INPUT_KEY_RCTRL);
	FWidgetSelectMode Mode = F_WIDGET_SELECT_MODE_SET;

	if (bCtrlDown && IsSelected())
		Mode = F_WIDGET_SELECT_MODE_SUB;
	else if (bCtrlDown && !IsSelected())
		Mode = F_WIDGET_SELECT_MODE_ADD;

	Select(ArrangedWidget.GetUserInterface(), Mode);

	return false;
}

// ----------------------------------------------------------------
// Function:	Select
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidget::Select(FUserInterface* pUI, FWidgetSelectMode Mode)
{
	pUI->InvokeEvent("SelectableWidget:Select", GetThis(), FNew FWidgetEvent_Select(GetThis(), Mode));
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidget::OnKeyboardScanCode(const FArrangedWidget& ArrangedWidget, const FInputState&, const FInputEvent&, const FInputEventScanCode& ScanCode)
{
	if (IsSelected() && ScanCode.IsPress())
	{
		FUserInterface* pUI = ArrangedWidget.GetUserInterface();

		if (ScanCode.GetScanCode() == F_INPUT_KEY_UP)
			pUI->InvokeEvent("SelectableWidget:SelectUp", GetThis(), FNew FWidgetEvent);
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_DOWN)
			pUI->InvokeEvent("SelectableWidget:SelectDown", GetThis(), FNew FWidgetEvent);
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_LEFT)
			pUI->InvokeEvent("SelectableWidget:SelectLeft", GetThis(), FNew FWidgetEvent);
		else if (ScanCode.GetScanCode() == F_INPUT_KEY_RIGHT)
			pUI->InvokeEvent("SelectableWidget:SelectRight", GetThis(), FNew FWidgetEvent);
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
void FSelectableWidgetGroup::Select(const FSharedPtr<FSelectableWidget>& Widget, FWidgetSelectMode Mode, bool bInvokeEvent)
{
	bool bAnyChanged = false;

	if (Mode == F_WIDGET_SELECT_MODE_SET)
	{
		// De-select previous
		for (int i = m_Selected.GetLength(); i--;)
		{
			FSharedPtr<FSelectableWidget> Selected = m_Selected.PopBack().Lock();
			if (Selected)
				Selected->SetSelectedFlag(false);

			bAnyChanged = true;
		}
	}

	if (Widget)
	{
		if (Mode == F_WIDGET_SELECT_MODE_SUB)
		{
			// Remove from selection
			m_Selected.Remove(Widget);
			Widget->SetSelectedFlag(false);
		}
		else
		{
			// Add to selection
			m_Selected.PushBack(Widget);
			Widget->SetSelectedFlag(true);
		}

		if (m_pArrangedWidget)
		{
			FUserInterface* pUI = m_pArrangedWidget->GetUserInterface();
			pUI->SetFocusedWidget(Widget);
		}

		bAnyChanged = true;
	}

	// Event
	if (bAnyChanged && bInvokeEvent && m_SelectEvent && m_pArrangedWidget)
	{
		FUserInterface* pUI = m_pArrangedWidget->GetUserInterface();
		pUI->InvokeEvent(m_SelectEvent, Widget, FNew FWidgetEvent);
	}

	// Safety check
	for (int i = m_Selected.GetLength(); i--;)
		F_ASSERT(m_Selected[i].Lock()->IsSelected());
}

// ----------------------------------------------------------------
// Function:	SelectFromUserData
// Description: N/A
// ----------------------------------------------------------------
void FSelectableWidgetGroup::SelectFromUserData(const FWeakPtr<FClass>& UserData, FWidgetSelectMode Mode, bool bInvokeEvent)
{
	if (!SelectFromUserData(GetThis(), UserData, Mode, bInvokeEvent))
		Select(FSharedPtr<FSelectableWidget>(), F_WIDGET_SELECT_MODE_SET, bInvokeEvent);
}

// ----------------------------------------------------------------
// Function:	SelectFromUserData
// Description: N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::SelectFromUserData(const FSharedPtr<FCompoundWidget>& Root, const FWeakPtr<FClass>& UserData, FWidgetSelectMode Mode, bool bInvokeEvent)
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
				Select(SelectableChild, Mode, bInvokeEvent);
				return true;
			}
		}

		// Recurse
		if (Children[i]->IsClass<FCompoundWidget>())
		{
			if (SelectFromUserData(Children[i], UserData, Mode, bInvokeEvent))
				return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetFirstSelected
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FSelectableWidget> FSelectableWidgetGroup::GetFirstSelected() const
{
	if (m_Selected.GetLength() > 0)
		return m_Selected[0].Lock();

	return FSharedPtr<FSelectableWidget>();
}

// ----------------------------------------------------------------
// Function:	GetAllSelected
// Description: N/A
// ----------------------------------------------------------------
FArray<FSharedPtr<FSelectableWidget>> FSelectableWidgetGroup::GetAllSelected() const
{
	FArray<FSharedPtr<FSelectableWidget>> AllSelected;
	AllSelected.Reserve(m_Selected.GetLength());

	for (int i = 0; i < m_Selected.GetLength(); i++)
	{
		FSharedPtr<FSelectableWidget> Selected = m_Selected[i].Lock();
		if (Selected)
			AllSelected.PushBack(Selected);
	}

	return AllSelected;
}

// ----------------------------------------------------------------
// Function:	Event_Select
// Description: N/A
// ----------------------------------------------------------------
bool FSelectableWidgetGroup::Event_Select(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FWidgetEvent_Select> SelectEvent = Event;
	Select(SelectEvent->GetWidget(), SelectEvent->GetMode(), true);

	return true;
}
