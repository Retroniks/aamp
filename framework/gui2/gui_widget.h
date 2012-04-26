// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/propertytree.h>
#include <framework/base/math/vec2.h>
#include <framework/render/canvas.h>

class FString;
class FInputState;
class FInputEvent;
class FInputEventScanCode;
class FWidgetDisplay;

enum FWidgetAlignment
{
	F_WIDGET_ALIGNMENT_TOP,
	F_WIDGET_ALIGNMENT_CENTER,
	F_WIDGET_ALIGNMENT_BOTTOM,
	F_WIDGET_ALIGNMENT_STRETCT
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

public:
	FWidget();
	~FWidget();

	// Construct widget
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Align widget to the layout rectangle
	virtual FCanvasRect Align(const FCanvasRect& LayoutRect);

	// Paint this widget
	virtual void OnPaint(FWidgetDisplay*, FCanvas*, const FCanvasRect&) { }
	// Returns true if the widget consider itself hit, otherwise false
	virtual bool OnHitTest(const ivec2& LocalPosition);
	// Called when text is typed
	virtual void OnKeyboardType(FWidgetDisplay*, const FInputState&, const FInputEvent&, const FString&) { }
	// Called when a key is pressed which is not considered as text input
	virtual void OnKeyboardScanCode(FWidgetDisplay*, const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(FWidgetDisplay*, const FInputState&) { }
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(FWidgetDisplay*, const FInputState&) { }
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(FWidgetDisplay*, const FInputState&, int Button) { return false; }
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDblClick(FWidgetDisplay* pWidgetDisplay, const FInputState& InputState, int Button)	{ return OnMouseClick(pWidgetDisplay, InputState, Button); }
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(FWidgetDisplay*, const FInputState&, int Button) { return false; }
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(FWidgetDisplay*, const FInputState&) { return false; }
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(FWidgetDisplay*, const FInputState&, int Delta) { return false; }

	// Returns the widgets preferred size
	virtual ivec2 GetPreferredSize(const ivec2& LayoutSize) const;

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromFile(const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromPropertyTree(const FPropertyTreeHashKey& PropertyTree);

private:
	// Fixed width. Only valid if > 0
	int16 m_FixedWidth;
	// Fixed width. Only valid if > 0
	int16 m_FixedHeight;
	// Vertical alignment
	FWidgetAlignment m_VerticalAlignment;
	// Horizontal alignment
	FWidgetAlignment m_HorizontalAlignment;
};
