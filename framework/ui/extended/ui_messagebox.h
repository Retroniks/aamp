// ----------------------------------------------------------------
// File: ui_messagebox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/widgets/ui_window.h>

// ----------------------------------------------------------------
// Class:		FMessageBoxParams
// Description: N/A
// ----------------------------------------------------------------
struct FMessageBoxParams
{
	// Layer layout to show message box in
	FSharedPtr<FLayerLayout> m_LayerLayout;
	// List of button options
	FArray<FString> m_Options;
	// Message
	FString m_Message;
};
	
// ----------------------------------------------------------------
// Class:		FMessageBox
// Description: N/A
// ----------------------------------------------------------------
class FMessageBox : public FPopupWindow
{
	F_CLASS_DECLARE(FMessageBox, FPopupWindow);

public:
	FMessageBox() : m_iSelectedOption(-1) { }
	~FMessageBox() { }

	// Open message box and returns the index of the button pressed or -1 if dismissed
	static int Open(FUserInterface*, const FMessageBoxParams&);
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

private:
	// Create content layout
	virtual void CreateContent(FUserInterface*);
	// Add buttons
	void ApplyParams(const FMessageBoxParams&);
	// When clicking on one of the option buttons
	bool Event_OnClickOption(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Optino buttons
	FArray<FSharedPtr<FWidget>> m_Buttons;
	// Option selected by the user
	int m_iSelectedOption;
};
