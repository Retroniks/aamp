// ----------------------------------------------------------------
// File: renderwavdialog.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/encoder/wavwriter.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/widget/ui_popupwindow.h>
#include <framework/ui/ui_event.h>
#include "../common/common.h"

class FCheckBox;
class FComboBox;
class FTextBox;

// ----------------------------------------------------------------
// Struct:		ARenderWavParams
// Description:	N/A
// ----------------------------------------------------------------
struct ARenderWavParams
{
	// Layer layout to show the dialog in
	FSharedPtr<FLayerLayout> m_LayerLayout;
	// Target integrated loudness in LUFS, only used when normalizing
	float32 m_TargetLUFS = -16.0f;
	// Level in dBFS that the limiter keeps the peaks under
	float32 m_LimiterCeilingDB = A_LIMITER_THRESHOLD;
	// Mixing sample rate in Hz
	int m_SampleRate = 48000;
	// Sample format of the WAV files
	FWavSampleFormat m_SampleFormat = FWavSampleFormat::INT_16;
	// Render every song at the target loudness
	bool m_bNormalize = false;
	// Replace existing files instead of skipping them
	bool m_bOverwrite = false;
	// Render one file per channel instead of the mix, without normalization or the limiter
	bool m_bStems = false;
	// Render each section of a song with more than one to a separate file
	bool m_bSections = false;
};

// ----------------------------------------------------------------
// Class:		ARenderWavDialog
// Description:	Asks for the settings of a WAV render
// ----------------------------------------------------------------
class ARenderWavDialog : public FPopupWindow
{
	F_CLASS_DECLARE(ARenderWavDialog, FPopupWindow);

public:
	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Opens the dialog. Returns true if the user accepted or false if dismissed. This is a blocking call
	static bool Open(FUserInterface*, ARenderWavParams&);

private:
	// Show the parameters in the widgets
	void ApplyParams(const ARenderWavParams&);
	// Read the parameters from the widgets
	void CollectParams(ARenderWavParams&);
	// Disable the widgets that stems do not use while stems are checked
	void UpdateEnabled();

	// Pressing Next
	bool Event_OnNext(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Pressing Cancel
	bool Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When typing in a textbox
	bool Event_OnType(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Checking or unchecking options
	bool Event_OnToggleOption(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Parameters accepted by the user
	ARenderWavParams m_Params;

	// Sample rate widget
	FComboBox* m_pSampleRateWidget = nullptr;
	// Bit depth widget
	FComboBox* m_pBitDepthWidget = nullptr;
	// Stems widget
	FCheckBox* m_pStemsWidget = nullptr;
	// Sections widget
	FCheckBox* m_pSectionsWidget = nullptr;
	// Normalize widget
	FCheckBox* m_pNormalizeWidget = nullptr;
	// Target loudness widget
	FTextBox* m_pTargetWidget = nullptr;
	// Limiter ceiling widget
	FTextBox* m_pCeilingWidget = nullptr;
	// Overwrite widget
	FCheckBox* m_pOverwriteWidget = nullptr;
};
