// ----------------------------------------------------------------
// File: renderwavdialog.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/stringtools.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/widget/ui_checkbox.h>
#include <framework/ui/widget/ui_combobox.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/ui.h>
#include "../common/songfilerenderer.h"
#include "renderwavdialog.h"

F_CLASS_REGISTER(ARenderWavDialog);

// Range of the target loudness, the same as aamp-cli accepts
inline constexpr float32 AAMP_RENDER_TARGET_LUFS_MIN = -70.0f;
inline constexpr float32 AAMP_RENDER_TARGET_LUFS_MAX = 0.0f;

// Sample format of each entry of the bit depth widget
inline constexpr FWavSampleFormat AAMP_RENDER_BIT_DEPTH_FORMATS[] = { FWavSampleFormat::INT_16, FWavSampleFormat::INT_24, FWavSampleFormat::FLOAT_32 };

// ----------------------------------------------------------------
// Function:	ParseTextBox
// Description:	Parse the text of the textbox if it is a number and nothing else
// ----------------------------------------------------------------
static bool ParseTextBox(const FTextBox* pTextBox, float32& rValue)
{
	const char* pEnd = nullptr;
	return FStringTools::ParseFloat32Prefix(pTextBox->GetText().GetPtr(), rValue, pEnd) && *pEnd == '\0';
}

// ----------------------------------------------------------------
// Function:	ClampTextBox
// Description:	Clamp a number in the textbox to a range
// ----------------------------------------------------------------
static void ClampTextBox(FTextBox* pTextBox, const float32 Min, const float32 Max)
{
	float32 Value = 0.0f;
	if (ParseTextBox(pTextBox, Value) && (Value < Min || Value > Max))
		pTextBox->SetText(FStringFormat("%.1f", float64(FClamp(Value, Min, Max))));
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavDialog::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	// Find widgets
	m_pSampleRateWidget = FSafeCast<FComboBox>(FindChildChecked("RenderWavDialog.SampleRate"));
	m_pBitDepthWidget = FSafeCast<FComboBox>(FindChildChecked("RenderWavDialog.BitDepth"));
	m_pStemsWidget = FSafeCast<FCheckBox>(FindChildChecked("RenderWavDialog.RenderStems"));
	m_pSectionsWidget = FSafeCast<FCheckBox>(FindChildChecked("RenderWavDialog.SplitSections"));
	m_pNormalizeWidget = FSafeCast<FCheckBox>(FindChildChecked("RenderWavDialog.Normalize"));
	m_pTargetWidget = FSafeCast<FTextBox>(FindChildChecked("RenderWavDialog.Target"));
	m_pCeilingWidget = FSafeCast<FTextBox>(FindChildChecked("RenderWavDialog.Ceiling"));
	m_pOverwriteWidget = FSafeCast<FCheckBox>(FindChildChecked("RenderWavDialog.Overwrite"));

	// Register events
	m_EventHandler.Register("RenderWavDialog:OnNext", FDelegateFactory::Create<&LThisClass::Event_OnNext>(this));
	m_EventHandler.Register("RenderWavDialog:OnCancel", FDelegateFactory::Create<&LThisClass::Event_OnCancel>(this));
	m_EventHandler.Register("RenderWavDialog:OnType", FDelegateFactory::Create<&LThisClass::Event_OnType>(this));
	m_EventHandler.Register("RenderWavDialog:OnToggleOption", FDelegateFactory::Create<&LThisClass::Event_OnToggleOption>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavDialog::Open(FUserInterface* pUI, ARenderWavParams& rParams)
{
	// Save focused widget
	const FWeakPtr<FWidget> FocusedWidget = pUI->GetFocusedWidget();

	// Create dialog
	FSharedPtr<ARenderWavDialog> Dialog = pUI->InstanceLayout("renderwavdialog");
	Dialog->ApplyParams(rParams);
	Dialog->OpenWindow(rParams.m_LayerLayout, nullptr, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_MODAL | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_ANIMATE, true);

	// Restore focused widget
	pUI->SetFocusedWidget(FocusedWidget.Lock());

	if (Dialog->GetReturnCode() != RETURNCODE_OK)
		return false;

	rParams.m_SampleRate = Dialog->m_Params.m_SampleRate;
	rParams.m_SampleFormat = Dialog->m_Params.m_SampleFormat;
	rParams.m_bNormalize = Dialog->m_Params.m_bNormalize;
	rParams.m_TargetLUFS = Dialog->m_Params.m_TargetLUFS;
	rParams.m_LimiterCeilingDB = Dialog->m_Params.m_LimiterCeilingDB;
	rParams.m_bOverwrite = Dialog->m_Params.m_bOverwrite;
	rParams.m_bStems = Dialog->m_Params.m_bStems;
	rParams.m_bSections = Dialog->m_Params.m_bSections;

	return true;
}

// ----------------------------------------------------------------
// Function:	ApplyParams
// Description:	N/A
// ----------------------------------------------------------------
void ARenderWavDialog::ApplyParams(const ARenderWavParams& Params)
{
	// Keep the parameters so a textbox that is not a number falls back to its value
	m_Params = Params;

	// A rate that is not offered selects the first one so there is always a selection
	m_pSampleRateWidget->SetSelected(FStringFormat("%i", Params.m_SampleRate));
	if (m_pSampleRateWidget->GetSelectedIndex() < 0)
		m_pSampleRateWidget->SetSelected(0);

	m_pBitDepthWidget->SetSelected(0);
	for (int i = 0; i < F_ARRAY_LENGTH(AAMP_RENDER_BIT_DEPTH_FORMATS); i++)
	{
		if (AAMP_RENDER_BIT_DEPTH_FORMATS[i] == Params.m_SampleFormat)
			m_pBitDepthWidget->SetSelected(i);
	}

	m_pNormalizeWidget->SetStatus(Params.m_bNormalize ? FCheckBox::STATUS_CHECKED : FCheckBox::STATUS_UNCHECKED);
	m_pTargetWidget->SetText(FStringFormat("%.1f", float64(Params.m_TargetLUFS)));
	m_pCeilingWidget->SetText(FStringFormat("%.1f", float64(Params.m_LimiterCeilingDB)));
	m_pOverwriteWidget->SetStatus(Params.m_bOverwrite ? FCheckBox::STATUS_CHECKED : FCheckBox::STATUS_UNCHECKED);
	m_pStemsWidget->SetStatus(Params.m_bStems ? FCheckBox::STATUS_CHECKED : FCheckBox::STATUS_UNCHECKED);
	m_pSectionsWidget->SetStatus(Params.m_bSections ? FCheckBox::STATUS_CHECKED : FCheckBox::STATUS_UNCHECKED);

	UpdateEnabled();
}

// ----------------------------------------------------------------
// Function:	CollectParams
// Description:	N/A
// ----------------------------------------------------------------
void ARenderWavDialog::CollectParams(ARenderWavParams& rParams)
{
	// The entries of the widget are the rates in Hz
	if (m_pSampleRateWidget->GetSelectedIndex() >= 0)
		rParams.m_SampleRate = FStringTools::ParseInt32(m_pSampleRateWidget->GetSelectedValue().GetPtr());

	const int iBitDepth = m_pBitDepthWidget->GetSelectedIndex();
	if (iBitDepth >= 0 && iBitDepth < F_ARRAY_LENGTH(AAMP_RENDER_BIT_DEPTH_FORMATS))
		rParams.m_SampleFormat = AAMP_RENDER_BIT_DEPTH_FORMATS[iBitDepth];

	rParams.m_bStems = m_pStemsWidget->GetStatus() == FCheckBox::STATUS_CHECKED;
	rParams.m_bSections = m_pSectionsWidget->GetStatus() == FCheckBox::STATUS_CHECKED;
	rParams.m_bNormalize = !rParams.m_bStems && m_pNormalizeWidget->GetStatus() == FCheckBox::STATUS_CHECKED;
	rParams.m_bOverwrite = m_pOverwriteWidget->GetStatus() == FCheckBox::STATUS_CHECKED;

	// A textbox that is not a number keeps the previous value
	float32 Value = 0.0f;
	if (ParseTextBox(m_pTargetWidget, Value))
		rParams.m_TargetLUFS = FClamp(Value, AAMP_RENDER_TARGET_LUFS_MIN, AAMP_RENDER_TARGET_LUFS_MAX);
	if (ParseTextBox(m_pCeilingWidget, Value))
		rParams.m_LimiterCeilingDB = FClamp(Value, AAMP_RENDER_CEILING_DB_MIN, AAMP_RENDER_CEILING_DB_MAX);
}

// ----------------------------------------------------------------
// Function:	UpdateEnabled
// Description:	N/A
// ----------------------------------------------------------------
void ARenderWavDialog::UpdateEnabled()
{
	const bool bRenderStems = m_pStemsWidget->GetStatus() == FCheckBox::STATUS_CHECKED;
	const bool bLoudnessNormalization = m_pNormalizeWidget->GetStatus() == FCheckBox::STATUS_CHECKED;

	m_pNormalizeWidget->SetDisabled(bRenderStems);
	m_pTargetWidget->SetDisabled(bRenderStems || !bLoudnessNormalization);
	m_pCeilingWidget->SetDisabled(bRenderStems);
}

// ----------------------------------------------------------------
// Function:	Event_OnNext
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavDialog::Event_OnNext(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	CollectParams(m_Params);
	CloseWindow(RETURNCODE_OK);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnCancel
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavDialog::Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	CloseWindow(RETURNCODE_DISMISS);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnType
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavDialog::Event_OnType(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = FSafeCast<FWidgetEvent_Input>(Event)->GetInputEvent();

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().IsPress())
	{
		const int ScanCode = InputEvent.GetScanCodeEvent().GetScanCode();
		if (ScanCode == F_INPUT_KEY_ESC)
			return Event_OnCancel(pUI, Event);
	}

	ClampTextBox(m_pTargetWidget, AAMP_RENDER_TARGET_LUFS_MIN, AAMP_RENDER_TARGET_LUFS_MAX);
	ClampTextBox(m_pCeilingWidget, AAMP_RENDER_CEILING_DB_MIN, AAMP_RENDER_CEILING_DB_MAX);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnToggleOption
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavDialog::Event_OnToggleOption(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	UpdateEnabled();

	return true;
}
