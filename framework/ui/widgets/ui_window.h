// ----------------------------------------------------------------
// File: ui_window.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widgets/ui_label.h>

class FLayerLayout;

// ----------------------------------------------------------------
// Class:		FWindow
// Description: N/A
// ----------------------------------------------------------------
class FWindow : public FCompoundWidgetSingle
{
	F_CLASS_DECLARE(FWindow, FCompoundWidgetSingle);

public:
	// Construct button
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Arrange child
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Focus event
	virtual void OnFocus();

	// Called when window is closed
	virtual void OnCloseWindow() { }

	// Open window
	void OpenWindow(const FSharedPtr<FLayerLayout>& Layer, const FSharedPtr<FWidget>& AlignRelative);
	// Close window
	void CloseWindow();

private:
	// Caption text
	FSharedPtr<FLabel> m_Caption;
	// Window content
	FSharedPtr<FWidget> m_Content;
	// Align relative to this widget
	FSharedPtr<FWidget> m_AlignRelative;
	// Layer visible in
	FWeakPtr<FWidget> m_Layer;
	// Time when window was opened 
	FTimestamp m_OpenTime;
};
