// ----------------------------------------------------------------
// File: aamp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/log/countinglogger.h>
#include <framework/app/application.h>
#include <framework/app/window.h>
#include <framework/graphics/gpu/gpu_thread.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/renderer/canvas.h>
#include <framework/graphics/renderer/rendercontext.h>
#include <framework/graphics/renderer/renderutil.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/dsp/dsp_channelgain.h>
#include <framework/audio/dsp/dsp_limiter.h>
#include <framework/audio/dsp/dsp_spectrumanalyzer.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/audio/decoder/decodervoice.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_stylesheet.h>
#include "mainframe.h"

struct FGpuContextDesc;

// ----------------------------------------------------------------
// Class:		AModulePlayerGuiApp
// Description:	N/A
// ----------------------------------------------------------------
class AModulePlayerGuiApp : public FApplication, public FWindowCallbacks
{
	F_CLASS_DECLARE(AModulePlayerGuiApp, FApplication);

	struct LStyle
	{
		FString m_Name;
		FString m_Filename;
	};

public:
	AModulePlayerGuiApp() = default;
	~AModulePlayerGuiApp() = default;

	// Parse the command line, mount the data and create the window, the user interface and the audio driver
	virtual int Initialize(int nArgs, const char** ppArgs, LOptions) override;
	// Save the state and release the audio driver and all graphics resources
	virtual void Finalize() override;
	// Update the frame rate limit, the automatic volume and the main frame
	virtual void Update(const FStepInfo&) override;
	// Paint the user interface to the off-screen framebuffer and blit it to the swapchain
	virtual void Render(FWindow*, const FStepInfo&) override;
	// Wait for the GPU thread to finish the previous frame
	virtual void WaitForPresent() override;
	// Forward input events to the user interface
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;

	// Nothing to do when the main window closes
	virtual void OnWindowClose(FWindow*) override { }
	// Nothing to do when the main window is exposed
	virtual void OnWindowExposed(FWindow*) override;
	// Close any open menu when the focus changes
	virtual void OnWindowFocusChanged(FWindow*, bool bFocus) override;
	// Nothing to do when the main window is resized
	virtual void OnWindowResize(FWindow*, const ivec2&) override { }
	// Forward a dropped file to the user interface
	virtual void OnDropFile(FWindow*, const FPath& File) override;
	// Forward dropped text to the user interface
	virtual void OnDropText(FWindow*, const FString& Text) override;

	// Set the linear master volume and apply it
	void SetVolume(float32 Volume);
	// Set the playing song's interpolation from the preference of its tracker type
	void ApplyInterpolation();
	// Get the interpolation preference of the song's tracker type
	bool GetInterpolation(const FModuleSong&) const;

	// Replace the preferences then apply and save them
	void SetPreferences(const FPropertyMapStringKey&);
	// Write the preferences file
	void SavePreferences();
	// Apply the preferences to the audio, the player and the visualization
	void ApplyPreferences();
	// Reset the preferences to their defaults
	void RestorePreferences();
	// Fill the list with the platform APIs of the audio driver
	void PopulateAudioAPIList(FArray<FString>& APIList) const;

	// Returns true for a smoke test, which saves nothing to the user directory
	bool IsSmokeTest() const { return m_bSmokeTest; }
	// Get the current preferences
	const FPropertyMapStringKey& GetPreferences() const { return m_Preferences; }
	// Get the template the preferences are built from
	const FPropertyMapStringKey& GetPreferencesTemplate() const { return m_PreferencesTemplate; }
	// Get the preferences the module loaders read
	const FModulePreferences& GetModulePreferences() const { return m_ModulePreferences; }

	// Get the application singleton
	static AModulePlayerGuiApp& GetInstance();

protected:
	// Add the aamp switches to the application ones
	virtual bool CollectCommandLineDefs(FCommandLineDefCollector&) const override;

private:
	// Mount the data directory, the save directory and the data archive
	void MountFileSystem();
	// Pick the GPU driver and create the main window, falling back to OpenGL3Drv if the preferred driver fails
	bool CreateMainWindow();
	// Create the GPU context and a window rendering through it, resetting both on failure
	bool TryCreateMainWindow(const FString& ClassName, FWindowDesc&, FGpuContextDesc&);
	// Load the precompiled shaders and commit them to the GPU context
	bool LoadShaders();
	// Create the render context and the render utilities and start the GPU thread
	void CreateRenderResources();
	// Create the canvas and the user interface and instance the main frame
	bool CreateUserInterface();

	// Store the window state, preferences and user layout
	void SaveState();
	// Stop the GPU thread and release the GPU resources then the context and the window
	void DestroyGraphics();

	// Read the window size and smoke test switches
	bool ParseTestSwitches();
	// Take the screenshot and terminate when the smoke test time is up
	void UpdateSmokeTest(const FStepInfo&);
	// Read the user interface back from the GPU and write it as an image, the format follows the extension
	bool TakeScreenshot(const FString& Filename);

	// Read the preferences template and the preferences file
	bool ReadPreferencesFile();
	// Discover styles and populate the preferences dropdown
	bool DiscoverStyles();
	// Build the default preferences and merge them with the ones read
	void LoadPreferences();
	// Check the version and the ranges of the important preferences
	bool VerifyPreferences();

	// Replace the master submix effects with the spectrum analyzer, volume and limiter
	void CreateEffectChain();
	// Apply the master volume to the player, the decoder and the volume effect
	void ApplyVolume();
	// Derive the frame rate limits from the display refresh rates and the reduced FPS preference
	void ApplyFrameRateLimiter();
	// Set the visualization of the pattern view
	void ApplyVisualization(int Visualization);

	// Recreate the audio driver, player and decoder voice if the audio preferences changed
	bool ApplyAudioDriverChanges();
	// Lower the volume while the limiter is reducing the gain
	void UpdateAutoVolume(const FStepInfo&);

	// Replay the shipped pipeline record and start recording if requested
	void ReplayPipelinesAndStartRecord();
	// Stop recording and write the pipeline record
	void StopAndSavePipelineRecord();

	// Load the selected style sheet for the display scale
	FStyleSheet* LoadStyleSheet(float32 DisplayScale);
	// Load the persistent layouts
	void LoadLayouts();
	// Load a bitmap for the style sheet
	bool LoadBitmap(const FString& Filename, FBitmap& rBitmap);
	// Load a type face for the style sheet
	FSharedPtr<const FTypeFace> LoadTypeFace(const FString& Name);
	// Parse a property file
	bool LoadPropertyMap(const FString& Filename, FPropertyMapStringKey&);

	// Restore the user interface settings
	void LoadUserLayout();
	// Store the user interface settings
	void SaveUserLayout();

private:
	FUniquePtr<FGpuContext> m_GpuContext;
	FSharedPtr<FWindow> m_MainWindow;
	FSharedPtr<AMainFrame> m_MainFrame;
	FUniquePtr<FCanvas> m_Canvas;
	FUniquePtr<FRenderContext> m_RenderContext;
	FUniquePtr<FUserInterface> m_UserInterface;
	FUniquePtr<FStyleSheet> m_StyleSheet;
	FUniquePtr<FGpuFramebuffer> m_UIFramebuffer;
	FUniquePtr<FRenderUtil> m_RenderUtil;
	FGpuThread m_GpuThread;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FUniquePtr<FModuleAudioPlayer> m_Player;
	FUniquePtr<FVoiceGroup<FAudioDecoderVoice>> m_DecoderVoiceGroup;

	FSharedPtr<FMixerDSP_SpectrumAnalyzer> m_SpectrumAnalyzerDSP;
	FSharedPtr<FMixerDSP_ChannelGain> m_VolumeDSP;
	FSharedPtr<FMixerDSP_Limiter> m_LimiterDSP;

	FModulePreferences m_ModulePreferences;
	FPropertyMapStringKey m_Preferences;
	FPropertyMapStringKey m_DefaultPreferences;
	FPropertyMapStringKey m_PreferencesTemplate;
	FArray<LStyle> m_Styles;

	float32 m_Volume = 1.0f; // Linear

	ivec2 m_WindowSizeOverride = ivec2(0, 0); // A component of 0 keeps the preference
	float32 m_DisplayScaleOverride = 0.0f; // Zero uses the window display scale
	FString m_SmokeTestScreenshot;
	float32 m_SmokeTestSeconds = 0.0f;
	FCountingLogger m_SmokeTestLog;
	FUniquePtr<FScopeLogger> m_SmokeTestLogScope; // After m_SmokeTestLog so the logger is removed before it is destroyed

	int m_iLastAudioDriver = 0;
	int m_iLastAudioAPI = 0;
	int m_iLastAudioRate = 0;
	int m_LastDecodeBufferSize = 0;
	int m_MaxFPSInFocus = 0;
	int m_MaxFPSNotInFocus = 0;

	int m_iLoadedStyle = -1;
	bool m_bStyleChangePending = false;
	bool m_bRecordPipelines = false;
	bool m_bSmokeTest = false;
};
