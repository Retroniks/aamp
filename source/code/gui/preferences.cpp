// ----------------------------------------------------------------
// File: preferences.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_combobox.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include <framework/ui/widget/ui_propertywidgets.h>
#include "preferences.h"
#include "aamp.h"

F_CLASS_REGISTER(APreferences);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool APreferences::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_EventHandler.Register("Preferences:Restore", FDelegateFactory::Create<&LThisClass::Event_Restore>(this));
	m_EventHandler.Register("Preferences:Changed", FDelegateFactory::Create<&LThisClass::Event_PropertyChanged>(this));

	PopulateAll();

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Restore
// Description:	N/A
// ----------------------------------------------------------------
bool APreferences::Event_Restore(FUserInterface*, const FSharedPtr<FWidgetEvent>& /*Event*/)
{
	AModulePlayerGuiApp& rApp = AModulePlayerGuiApp::GetInstance();

	rApp.RestorePreferences();
	rApp.SavePreferences();
	rApp.ApplyPreferences();

	PopulateAll();

	InvokeEvent("MainFrame:OnPreferencesRestored");

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_PropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
bool APreferences::Event_PropertyChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	AModulePlayerGuiApp& rApp = AModulePlayerGuiApp::GetInstance();

	// Set preferences
	FSharedPtr<FPropertyGrid> PropertyGrid = Event->GetSource();
	const FPropertyMapStringKey FinalProperties = PropertyGrid->GetFinalProperties();
	rApp.SetPreferences(FinalProperties);

	// Recreate property grid if something else changed
	if (FinalProperties != rApp.GetPreferences())
		PopulateAll();
	else
		PopulateApiList();

	return true;
}

// ----------------------------------------------------------------
// Function:	PopulateAll
// Description:	N/A
// ----------------------------------------------------------------
void APreferences::PopulateAll()
{
	const AModulePlayerGuiApp& App = AModulePlayerGuiApp::GetInstance();

	FSharedPtr<FPropertyGrid> PropertyGrid = FindChildChecked("Menu.Preferences.PropertyGrid");
	PropertyGrid->Create(App.GetPreferencesTemplate(), App.GetPreferences());
	PropertyGrid->SetChangeEvent("Preferences:Changed");

	PopulateApiList();
	PopulateDriverList();
	PopulateGpuDriverList();
	PopulateStyleList();
}

// ----------------------------------------------------------------
// Function:	PopulateApiList
// Description:	N/A
// ----------------------------------------------------------------
void APreferences::PopulateApiList()
{
	const AModulePlayerGuiApp& App = AModulePlayerGuiApp::GetInstance();

	FSharedPtr<FPropertyWidgetComboBox> PropertyWidgetComboBox = FindChildChecked("Preferences.AudioAPI");
	FSharedPtr<FComboBox> ComboBox = PropertyWidgetComboBox->GetValueWidget();
	FArray<FString> ApiList;

	App.PopulateAudioApiList(ApiList);
	ComboBox->SetValues(ApiList);
}

// ----------------------------------------------------------------
// Function:	PopulateDriverList
// Description:	N/A
// ----------------------------------------------------------------
void APreferences::PopulateDriverList()
{
	FSharedPtr<FPropertyWidgetComboBox> PropertyWidgetComboBox = FindChildChecked("Preferences.AudioDriver");
	FSharedPtr<FComboBox> ComboBox = PropertyWidgetComboBox->GetValueWidget();
	FArray<FString> DriverList;

#if F_WITH_AUDIODRV_MINIAUDIO
	DriverList.PushBack("MiniAudio");
#endif
#if F_WITH_AUDIODRV_PORTAUDIO
	DriverList.PushBack("PortAudio");
#endif
#if F_WITH_AUDIODRV_SDL
	DriverList.PushBack("SDL");
#endif

	ComboBox->SetValues(DriverList);
}

// ----------------------------------------------------------------
// Function:	PopulateGpuDriverList
// Description:	N/A
// ----------------------------------------------------------------
void APreferences::PopulateGpuDriverList()
{
	FSharedPtr<FPropertyWidgetComboBox> PropertyWidgetComboBox = FindChildChecked("Preferences.GpuDriver");
	FSharedPtr<FComboBox> ComboBox = PropertyWidgetComboBox->GetValueWidget();
	FArray<FString> DriverList;

#if F_WITH_GPUDRV_OPENGL
	DriverList.PushBack("OpenGL");
#endif
#if F_WITH_GPUDRV_VULKAN
	DriverList.PushBack("Vulkan");
#endif
#if F_WITH_GPUDRV_SDL
	DriverList.PushBack("SDL GPU");
#endif

	ComboBox->SetValues(DriverList);
}

// ----------------------------------------------------------------
// Function:	PopulateStyleList
// Description:	N/A
// ----------------------------------------------------------------
void APreferences::PopulateStyleList()
{
	const AModulePlayerGuiApp& App = AModulePlayerGuiApp::GetInstance();

	FSharedPtr<FPropertyWidgetComboBox> PropertyWidgetComboBox = FindChildChecked("Preferences.Style");
	FSharedPtr<FComboBox> ComboBox = PropertyWidgetComboBox->GetValueWidget();
	FArray<FString> StyleList;

	App.PopulateStyleList(StyleList);
	ComboBox->SetValues(StyleList);
}
