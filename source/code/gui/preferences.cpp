// ----------------------------------------------------------------
// File: preferences.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h> // TEMP
#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include "preferences.h"
#include "mainframe.h"

F_CLASS_REGISTER(APreferences);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool APreferences::Construct(FUserInterface* pUI, const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(pUI, Properties))
		return false;

	m_EventHandler.Register("Preferences:Changed", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_PropertyChanged>(this));

	//FSharedPtr<AMainFrame> MainFrame = pUI->GetRootWidget();
	//MainFrame->Get

	FPropertyMapStringKey Preferences;
	if (FPropertyUtil::ParseText("../ui/preferences_template.upf", Preferences))
	{
		FSharedPtr<FPropertyGrid> PreferencesWidget = FindChild("Menu.Preferences.PropertyGrid");
		PreferencesWidget->Create(Preferences, FPropertyMapStringKey());
		PreferencesWidget->SetChangeEvent("Preferences:Changed");
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_PropertyChanged
// Description: N/A
// ----------------------------------------------------------------
bool APreferences::Event_PropertyChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	//FSharedPtr<FPropertyGrid> PropertyGrid = Event->GetSource();
	//auto p = PropertyGrid->GetFinalProperties();

	return true;
}
