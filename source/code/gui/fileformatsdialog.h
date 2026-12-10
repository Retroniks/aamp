// ----------------------------------------------------------------
// File: fileformatsdialog.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/widget/ui_popupwindow.h>

// ----------------------------------------------------------------
// Class:		AFileFormatsDialog
// Description:	N/A
// ----------------------------------------------------------------
class AFileFormatsDialog : public FPopupWindow
{
	F_CLASS_DECLARE(AFileFormatsDialog, FPopupWindow);

public:
	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Return the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Open window without waiting for it to close
	static void Open(FUserInterface*, const FSharedPtr<FLayerLayout>&);

private:
	// Create rows from data file
	void AddRows(const FPropertyMapStringKey&);
	// Close dialog
	bool Event_OnClose(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	FWidgetEventHandler m_EventHandler;
};
