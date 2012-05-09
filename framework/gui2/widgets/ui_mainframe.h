// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_mainframe.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/gui2/ui_compoundwidget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMainFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMainFrame : public FCompoundWidget
{
	F_CLASS_DECLARE(FMainFrame, FCompoundWidget);

public:
	// Construct main frame
	bool Construct(const FPropertyTreeHashKey&);
	// Arrange children
	void OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget);
	// Paint mainframe
	void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);

private:
	// Set the child
	void AddChild(const FSharedPtr<FWidget>& Child, const FPropertyTreeHashKey&);

	// Child widget is usually a panel organizing the content inside the window
	FSharedPtr<FWidget> m_Child;

	FArray<FWidget> m_Windows;
};
