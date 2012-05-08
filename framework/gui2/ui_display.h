// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_display.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/graphics/raster/canvas.h>
#include "ui_widget.h"

class FUIStyle;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIDisplay
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIDisplay
{
public:
	// Paint
	void Paint(FUIStyle*, FCanvas*, const FCanvasRect& Viewport);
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
	// Arranged widget structure
	FArrangedWidget m_ArrangedWidget;
	// Mouse position
	ivec2 m_MousePosition;
};
