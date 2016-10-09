// ----------------------------------------------------------------
// File: aamp_gui.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/app/application.h>
#include <framework/app/window.h>
#include <framework/gpu/gpu_thread.h>
#include <framework/graphics/renderer/defaultcanvas.h>
#include <framework/graphics/renderer/rendercontext.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_stylesheet.h>

// ----------------------------------------------------------------
// Class:		FModulePlayerGUIApp
// Description: N/A
// ----------------------------------------------------------------
class FModulePlayerGUIApp : public FApplication, public FWindowCallbacks
{
	F_CLASS_DECLARE(FModulePlayerGUIApp, FApplication);

public:
	FModulePlayerGUIApp() : m_Canvas(128) { }

	virtual bool Initialize(int nArgs, const char** ppArgs) override;
	virtual void Finalize() override;
	virtual void Update(const FStepInfo&) override;
	virtual void Render(FWindow*, const FStepInfo&) override;
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;

	virtual void OnClose(FWindow*) override { }
	virtual void OnExposed(FWindow*) override;
	virtual void OnResize(FWindow*, const ivec2&) override { }

	FString ResolvePath(const FString& In) { return m_BasePath.GetString() + In; }

	void SetPreferences(const FPropertyMapStringKey&);
	const FPropertyMapStringKey& GetPreferences() const { return m_Preferences; }
	const FPropertyMapStringKey& GetPreferencesTemplate() const { return m_PreferencesTemplate; }

	static FModulePlayerGUIApp& GetInstance();

private:
	void LoadPreferences();
	void SavePreferences();
	void ApplyPreferences();

	void LoadMenus();
	bool LoadBitmap(const FString& Filename, FBitmap& rBitmap);
	FSharedPtr<const FTypeFace> LoadTypeFace(const FString& Name);

private:
	FSharedPtr<FWindow> m_MainWindow;
	FRenderContext m_RenderContext;
	FUserInterface m_UserInterface;
	FDefaultCanvas m_Canvas;
	FStyleSheet m_StyleSheet;
	FGpuThread m_GpuThread;
	FPath m_BasePath;

	FPropertyMapStringKey m_Preferences;
	FPropertyMapStringKey m_PreferencesTemplate;
};
