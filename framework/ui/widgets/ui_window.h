// ----------------------------------------------------------------
// File: ui_window.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widgets/ui_label.h>

class FLayer;
class FLayerLayout;

// ----------------------------------------------------------------
// Class:		FPopupWindow
// Description: N/A
// ----------------------------------------------------------------
class FPopupWindow : public FCompoundWidgetSingle
{
	F_CLASS_DECLARE(FPopupWindow, FCompoundWidgetSingle);

public:
	enum LReturnCode
	{
		RETURNCODE_OK,			// Closed with ok
		RETURNCODE_CANCEL,		// Cancel was pressed
		RETURNCODE_REMOVED,		// User interfaced was destroyed
	};

	FPopupWindow();
	~FPopupWindow();

	// Construct button
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Arrange child
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Focus event
	virtual void OnFocusChanged(const FArrangedWidget&, bool bHaveFocus);
	// Called when removed from user-interface
	virtual void OnRemoved(FUserInterface*);

	// Open window
	void Open(const FSharedPtr<FLayerLayout>& Layer, const FSharedPtr<FWidget>& AlignRelative, bool bBlockUntilClose, bool bAnimate);
	// Close window
	void Close(LReturnCode ReturnCode);
	// Returns the return code from Close
	LReturnCode GetReturnCode() const { return m_ReturnCode; }

private:
	//// Caption text
	//FSharedPtr<FLabel> m_Caption;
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
	// Time when window was opened 
	FTimestamp m_OpenTime;
	// Return code given in Close
	LReturnCode m_ReturnCode;
};
