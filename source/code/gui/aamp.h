// ----------------------------------------------------------------
// File: aamp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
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

// ----------------------------------------------------------------
// Class:		AModulePlayerGUIApp
// Description:	N/A
// ----------------------------------------------------------------
class AModulePlayerGUIApp : public FApplication, public FWindowCallbacks
{
	F_CLASS_DECLARE(AModulePlayerGUIApp, FApplication);

public:
	virtual int Initialize(int nArgs, const char** ppArgs, LOptions) override;
	virtual void Finalize() override;
	virtual void Update(const FStepInfo&) override;
	virtual void Render(FWindow*, const FStepInfo&) override;
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;

	virtual void OnWindowClose(FWindow*) override { }
	virtual void OnWindowExposed(FWindow*) override;
	virtual void OnWindowFocusChanged(FWindow*, bool bFocus) override;
	virtual void OnWindowResize(FWindow*, const ivec2&) override { }
	virtual void OnDropFile(FWindow*, const FPath& File) override;
	virtual void OnDropText(FWindow*, const FString& Text) override;

	void SetVolume(float32 Volume);
	void ApplyVolume();
	void ApplyInterpolation();
	void ApplyFrameRateLimiter();

	void SetPreferences(const FPropertyMapStringKey&);
	void ApplyPreferences();
	bool ReadPreferencesFile();
	bool LoadPreferences();
	bool VerifyPreferences();
	void SavePreferences();
	void RestorePreferences();

	void PopulateAudioAPIList(FArray<FString>& APIList) const;

	const FPropertyMapStringKey& GetPreferences() const { return m_Preferences; }
	const FPropertyMapStringKey& GetPreferencesTemplate() const { return m_PreferencesTemplate; }
	const FModulePreferences& GetModulePreferences() const { return m_ModulePreferences; }

	static AModulePlayerGUIApp& GetInstance();

protected:
	virtual bool CollectCommandLineDefs(FCommandLineDefCollector&) const override;

private:
	bool ApplyAudioDriverChanges();
	void UpdateAutoVolume(const FStepInfo&);
	void ReplayPipelinesAndStartRecord();
	void StopAndSavePipelineRecord();

	bool LoadStyleSheet();
	void LoadLayouts();
	bool LoadBitmap(const FString& Filename, FBitmap& rBitmap);
	FSharedPtr<const FTypeFace> LoadTypeFace(const FString& Name);
	bool LoadPropertyMap(const FString& Filename, FPropertyMapStringKey&);

	void LoadUserLayout();
	void SaveUserLayout();

private:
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

	fp32 m_Volume = 1.0f; // Linear

	// Display scale the current style sheet was built with, tracked here because the interface syncs its own from the window every frame
	float32 m_StyleSheetDisplayScale = 0.0f;

	int m_iLastAudioAPI = 0;
	int m_iLastAudioRate = 0;
	int m_MaxFPSInFocus = 0;
	int m_MaxFPSNotInFocus = 0;

	bool m_bRecordPipelines = false;
};
