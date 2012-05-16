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
	// Arrange widgets recursively
	void ArrangeRecursively(FUIStyle*, const FCanvasRect& Viewport);
	// Paint widgets recursively
	void PaintRecursively(FUIStyle*, FCanvas*, const FArrangedWidget&);

	void UpdateHoveredPath();
	bool UpdateHovered(const FArrangedWidget& ArrangedWidget);

private:
	// Root widget
	FSharedPtr<FWidget> m_RootWidget;
	// A branch in the widget tree
	FArray<const FArrangedWidget*> m_HoveredPath;
	// Arranged widget structure
	FArrangedWidget m_ArrangedWidget;
	// Mouse position
	ivec2 m_MousePosition;
};
