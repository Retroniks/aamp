// ----------------------------------------------------------------
// File: ui_window.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/layouts/ui_filllayout.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/widgets/ui_label.h>

class FLayer;
class FLayerLayout;

// ----------------------------------------------------------------
// Class:		FPopupWindow
// Description: N/A
// ----------------------------------------------------------------
class FPopupWindow : public FFillLayout
{
	F_CLASS_DECLARE(FPopupWindow, FCompoundWidgetSingle);

public:
	enum LReturnCode
	{
		RETURNCODE_OK,			// Closed successfully
		RETURNCODE_DISMISS,		// Window was dismissed by the user
		RETURNCODE_REMOVED,		// User interfaced was destroyed
	};

	FPopupWindow();
	~FPopupWindow();

	// Construct button
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Focus event
	virtual void OnFocusChanged(const FArrangedWidget&, bool bHaveFocus);
	// Called when removed from user-interface
	virtual void OnRemoved(FUserInterface*);

	// OpenWindow window
	void OpenWindow(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags, bool bBlocking);
	// CloseWindow window
	void CloseWindow(LReturnCode ReturnCode);
	// Returns the return code from CloseWindow
	LReturnCode GetReturnCode() const { return m_ReturnCode; }

private:
	// Create content layout
	virtual void CreateContent(FUserInterface*) pure;

	// Window content
	FSharedPtr<FWidget> m_Content;
	// Align relative to this widget
	FSharedPtr<FWidget> m_AlignRelative;
	// Layer layout
	FWeakPtr<FWidget> m_LayerLayout;
	// Layer
	FSharedPtr<FLayer> m_Layer;
	// Event signaled when closed
	FEvent m_CloseEvent;
	// Return code given in CloseWindow
	LReturnCode m_ReturnCode;
};
