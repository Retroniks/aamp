// ----------------------------------------------------------------
// File: renderwavprogress.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/widget/ui_popupwindow.h>
#include <framework/ui/ui_event.h>

class FLabel;

// ----------------------------------------------------------------
// Class:		ARenderWavProgress
// Description:	Shows the progress of a WAV render and collects the cancel request of the user
// ----------------------------------------------------------------
class ARenderWavProgress : public FPopupWindow
{
	F_CLASS_DECLARE(ARenderWavProgress, FPopupWindow);

public:
	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Called when removed from user-interface
	virtual void OnRemoved() override;
	// Called when a key is pressed which is not considered as text input
	virtual bool OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Opens the popup without blocking
	static FSharedPtr<ARenderWavProgress> Open(FUserInterface*, const FSharedPtr<FLayerLayout>&);
	// Shows a message, can be called from any thread
	void SetMessage(const FString&);
	// Closes the popup, can be called from any thread
	void Close();
	// Returns the flag that is set when the user cancels, dismisses the popup or the user interface is removed
	const std::atomic<bool>& GetCancelFlag() const { return m_bCancel; }

private:
	// Pressing Cancel
	bool Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Event handler
	FWidgetEventHandler m_EventHandler;
	// Message widget
	FLabel* m_pMessageWidget = nullptr;
	// Set when the render should stop
	std::atomic<bool> m_bCancel = false;
};
