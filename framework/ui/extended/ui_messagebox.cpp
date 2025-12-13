// ----------------------------------------------------------------
// File: ui_messagebox.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/widget/ui_label.h>
#include <framework/ui/widget/ui_button.h>
#include <framework/ui/ui.h>
#include "ui_messagebox.h"

F_CLASS_REGISTER(FMessageBox);

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
int FMessageBox::Open(FUserInterface* pUI, const FMessageBoxParams& Params)
{
	// Save focused widget
	const FWeakPtr<FWidget> FocusedWidget = pUI->GetFocusedWidget();

	// Create message box
	FSharedPtr<FMessageBox> MessageBox = pUI->InstanceLayout("ui_messagebox");
	MessageBox->ApplyParams(Params);
	MessageBox->OpenWindow(Params.m_LayerLayout, nullptr, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_MODAL | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_ANIMATE, true);

	// Restore focused widget
	pUI->SetFocusedWidget(FocusedWidget.Lock());

	// Handle return code
	if (MessageBox->GetReturnCode() == FPopupWindow::RETURNCODE_OK)
		return MessageBox->m_iSelectedOption;
	else
		return -1;
}

// ----------------------------------------------------------------
// Function:	ApplyParams
// Description: N/A
// ----------------------------------------------------------------
void FMessageBox::ApplyParams(const FMessageBoxParams& Params)
{
	// Set caption
	FSharedPtr<FLabel> CaptionWidget = FindChild("FMessageBox.Caption");
	CaptionWidget->SetText(Params.m_Caption);

	// Set message
	FSharedPtr<FLabel> MessageWidget = FindChild("FMessageBox.Message");
	MessageWidget->SetText(Params.m_Message);

	// Create buttons
	FSharedPtr<FCompoundWidgetLinear> ButtonLayout = FindChild("FMessageBox.ButtonLayout");

	const int nButtons = Params.m_Options.GetNum();
	for (int i = 0; i < nButtons; i++)
	{
		// Generate a unique event name
		const FStringHash EventName = FStringFormat("FMessageBox.Button%i", i);

		// Create button
		FSharedPtr<FButton> Button = New<FButton>();
		Button->SetText(Params.m_Options[i]);
		Button->SetEvent(EventName);
		Button->SetStyle("FMESSAGEBOX.BUTTON");

		// Add button
		m_Buttons.PushBack(Button);
		ButtonLayout->AddChild(Button);

		// Register event
		m_EventHandler.Register(EventName, FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnClickOption>(this));
	}
}

// ----------------------------------------------------------------
// Function:	Event_OnClickOption
// Description: N/A
// ----------------------------------------------------------------
bool FMessageBox::Event_OnClickOption(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	m_iSelectedOption = m_Buttons.Find(Event->GetSource()).GetValueOr(-1);

	CloseWindow(RETURNCODE_OK);

	return true;
}
