// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_display.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/render/canvas.h>
#include "gui_widget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetDisplay
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetDisplay
{
public:
	// Paint
	void Paint(FCanvas* pCanvas, const FCanvasRect& Viewport);
	// Update
	void Update(const FStepInfo&, const FInputState&);
	// Handle and dispatch input events
	void HandleInputEvent(const FInputState&, const FInputEvent&);
	// Start text input
	void StartTextInput();
	// Stop text input
	void StopTextInput();

	// Sets the root widget for this display
	void SetRootWidget(const FSharedPtr<FWidget>& Widget) { m_RootWidget = Widget; }

private:
	// Root widget
	FSharedPtr<FWidget> m_RootWidget;
	// Mouse position
	ivec2 m_MousePosition;
};
