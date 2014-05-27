// ----------------------------------------------------------------
// File: ui_messagebox.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/widgets/ui_label.h>
#include <framework/ui/widgets/ui_button.h>
#include <framework/ui/ui.h>
#include "ui_messagebox.h"

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
int FMessageBox::Open(FUserInterface* pUI, const FMessageBoxParams& Params)
{
	FSharedPtr<FMessageBox> MessageBox = FClassFactory::Create<FMessageBox>();
	MessageBox->CreateContent(pUI);
	MessageBox->ApplyParams(Params);
	MessageBox->OpenWindow(pUI, Params.m_LayerLayout, FSharedPtr<FWidget>(), FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_MODAL | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_ANIMATE, true);

	if (MessageBox->GetReturnCode() == FPopupWindow::RETURNCODE_OK)
		return MessageBox->m_iSelectedOption;
	else
		return -1;
}

// ----------------------------------------------------------------
// Function:	CreateContent
// Description: N/A
// ----------------------------------------------------------------
void FMessageBox::CreateContent(FUserInterface* pUI)
{
	if (!m_Child)
	{
		const auto& Layout = pUI->GetLayout("ui_messagebox");
		SetChild( CreateFromLayout(Layout) );
	}
}

// ----------------------------------------------------------------
// Function:	ApplyParams
// Description: N/A
// ----------------------------------------------------------------
void FMessageBox::ApplyParams(const FMessageBoxParams& Params)
{
	// Set message
	FSharedPtr<FLabel> MessageWidget = safe_cast<FCompoundWidget>(m_Child)->FindChild("FMessageBox.Message");
	MessageWidget->SetText(Params.m_Message);

	// Create buttons
	FSharedPtr<FCompoundWidgetLinear> ButtonLayout = safe_cast<FCompoundWidget>(m_Child)->FindChild("FMessageBox.ButtonLayout");

	const int nButtons = Params.m_Options.GetLength();
	for (int i = 0; i < nButtons; i++)
	{
		// Generate a unique event name
		FStringHash EventName = FStringFormat("FMessageBox.Button%i", i);

		// Create button
		FSharedPtr<FButton> Button = FClassFactory::Create<FButton>();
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
	const FSharedPtr<FWidget>& Source = Event->GetSource();

	for (int i = 0; i < m_Buttons.GetLength(); i++)
	{
		if (m_Buttons[i] == Source)
			m_iSelectedOption = i;
	}

	CloseWindow(RETURNCODE_OK);

	return true;
}
