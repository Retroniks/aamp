// ----------------------------------------------------------------
// File: preferences.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include "preferences.h"
#include "aamp_gui.h"

F_CLASS_REGISTER(APreferences);

// ----------------------------------------------------------------
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool APreferences::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_EventHandler.Register("Preferences:Restore", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_Restore>(this));
	m_EventHandler.Register("Preferences:Changed", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_PropertyChanged>(this));

	const auto& App = AModulePlayerGUIApp::GetInstance();

	FSharedPtr<FPropertyGrid> PreferencesWidget = FindChild("Menu.Preferences.PropertyGrid");
	PreferencesWidget->Create(App.GetPreferencesTemplate(), App.GetPreferences());
	PreferencesWidget->SetChangeEvent("Preferences:Changed");

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Restore
// Description: N/A
// ----------------------------------------------------------------
bool APreferences::Event_Restore(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	auto& rApp = AModulePlayerGUIApp::GetInstance();

	rApp.RestorePreferences();
	rApp.ApplyPreferences();

	FSharedPtr<FPropertyGrid> PreferencesWidget = FindChild("Menu.Preferences.PropertyGrid");
	PreferencesWidget->Create(rApp.GetPreferencesTemplate(), rApp.GetPreferences());

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_PropertyChanged
// Description: N/A
// ----------------------------------------------------------------
bool APreferences::Event_PropertyChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FPropertyGrid> PropertyGrid = Event->GetSource();
	AModulePlayerGUIApp::GetInstance().SetPreferences(PropertyGrid->GetFinalProperties());

	return true;
}
