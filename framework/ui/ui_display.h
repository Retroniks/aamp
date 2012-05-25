// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_display.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/graphics/raster/canvas.h>
//#include "ui_widget.h"
#include "ui_event.h"

class FWidget;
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

	// Sets the root widget
	void SetRootWidget(const FSharedPtr<FWidget>& Widget) { m_RootWidget = Widget; }
	// Sets the currently focused widget
	void SetFocusedWidget(const FSharedPtr<FWidget>& Widget) { m_FocusedWidget = Widget; }

	FUIEventDispatcher m_EventDispatcher;

private:
	// Arrange widgets recursively
	void ArrangeRecursively(FUIStyle*, const FCanvasRect& Viewport);
	// Paint widgets recursively
	void PaintRecursively(FUIStyle*, FCanvas*, const FArrangedWidget&);

	// Handle mouse move event
	void HandleMouseMove(const FInputState&);
	// Handle mouse wheel event
	void HandleMouseWheel(const FInputState&, int Value);
	// Handle mouse click event
	void HandleMouseClick(const FInputState&, int Button);
	// Handle mouse release event
	void HandleMouseRelease(const FInputState&, int Button);

	// Update the hovered widget path (from leaf to root)
	void UpdateHoveredPath();
	// Recursive helper function
	bool UpdateHoveredPathHelper(const FArrangedWidget& ArrangedWidget);

private:
	// Root widget
	FSharedPtr<FWidget> m_RootWidget;
	// Focused widget
	FWeakPtr<FWidget> m_FocusedWidget;
	// A branch in the widget tree
	FArray<const FArrangedWidget*> m_HoveredPath;
	// Arranged widget structure
	FArrangedWidget m_ArrangedWidget;
	// Mouse position
	ivec2 m_MousePosition;
};
