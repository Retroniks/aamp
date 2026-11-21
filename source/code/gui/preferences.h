// ----------------------------------------------------------------
// File: preferences.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layout/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		APreferences
// Description:	N/A
// ----------------------------------------------------------------
class APreferences : public FFillLayout
{
	F_CLASS_DECLARE(APreferences, FFillLayout);

public:
	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

private:
	bool Event_Restore(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_PropertyChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	void PopulateAll();
	void PopulateApiList();
	void PopulateDriverList();
	void PopulateGpuDriverList();
	void PopulateStyleList();

private:
	FWidgetEventHandler m_EventHandler;
};
