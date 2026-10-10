// ----------------------------------------------------------------
// File: renderwavprogress.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/ui/widget/ui_label.h>
#include <framework/ui/ui.h>
#include "renderwavprogress.h"

F_CLASS_REGISTER(ARenderWavProgress);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavProgress::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	// Find widgets
	m_pMessageWidget = FSafeCast<FLabel>(FindChildChecked("RenderWavProgress.Message"));

	// Register events
	m_EventHandler.Register("RenderWavProgress:OnCancel", FDelegateFactory::Create<&LThisClass::Event_OnCancel>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	OnRemoved
// Description:	The user interface is going away so the render has to stop
// ----------------------------------------------------------------
void ARenderWavProgress::OnRemoved()
{
	m_bCancel.store(true, std::memory_order_relaxed);

	LSuperClass::OnRemoved();
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description:	ESC dismisses the popup, which also cancels the render
// ----------------------------------------------------------------
bool ARenderWavProgress::OnKeyboardScanCode(const FInputState& InputState, const FInputEvent& InputEvent, const FInputEventScanCode& ScanCodeEvent)
{
	if (ScanCodeEvent.IsPress() && ScanCodeEvent.GetScanCode() == F_INPUT_KEY_ESC)
		m_bCancel.store(true, std::memory_order_relaxed);

	return LSuperClass::OnKeyboardScanCode(InputState, InputEvent, ScanCodeEvent);
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<ARenderWavProgress> ARenderWavProgress::Open(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout)
{
	pUI->LockMutex();

	FSharedPtr<ARenderWavProgress> Progress = pUI->InstanceLayout("renderwavprogress");
	Progress->OpenWindow(LayerLayout, nullptr, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_MODAL | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_ANIMATE, false);

	pUI->UnlockMutex();

	return Progress;
}

// ----------------------------------------------------------------
// Function:	SetMessage
// Description:	N/A
// ----------------------------------------------------------------
void ARenderWavProgress::SetMessage(const FString& Message)
{
	FUserInterface* pUI = GetUserInterface();

	pUI->LockMutex();
	m_pMessageWidget->SetText(Message);
	pUI->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
void ARenderWavProgress::Close()
{
	FUserInterface* pUI = GetUserInterface();

	pUI->LockMutex();
	CloseWindow(RETURNCODE_OK);
	pUI->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	Event_OnCancel
// Description:	N/A
// ----------------------------------------------------------------
bool ARenderWavProgress::Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_bCancel.store(true, std::memory_order_relaxed);

	return true;
}
