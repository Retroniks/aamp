// ----------------------------------------------------------------
// File: ui_popupwindow.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layout/ui_filllayout.h>
#include <framework/ui/layout/ui_layerlayout.h>

// ----------------------------------------------------------------
// Class:		FPopupWindow
// Description: N/A
// ----------------------------------------------------------------
class FPopupWindow : public FFillLayout
{
	F_CLASS_DECLARE(FPopupWindow, FFillLayout);

public:
	enum LReturnCode
	{
		RETURNCODE_OK,			// Closed successfully
		RETURNCODE_DISMISS,		// Window was dismissed by the user
		RETURNCODE_REMOVED,		// User interfaced was destroyed
	};

	FPopupWindow();
	~FPopupWindow();

	// Construct
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Called when removed from user-interface
	virtual void OnRemoved(FUserInterface*) override;
	// Called when a key is pressed which is not considered as text input
	virtual bool OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&) override;

	// Open window
	void OpenWindow(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags, bool bBlocking);
	// Close window
	void CloseWindow(LReturnCode ReturnCode);
	// Returns the return code from CloseWindow
	LReturnCode GetReturnCode() const { return m_ReturnCode; }

private:
	// Create content layout
	virtual void CreateContent(FUserInterface*) { }

	// Layer layout
	FWeakPtr<FWidget> m_LayerLayout;
	// Layer
	FSharedPtr<FLayer> m_Layer;
	// Event signaled when closed
	FEvent m_CloseEvent;
	// Return code given in CloseWindow
	LReturnCode m_ReturnCode;
};
