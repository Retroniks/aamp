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
	F_WIDGET_ALIGNMENT_STRECT
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMargin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMargin
{
public:
	// Constructs a zero-size margin
	FMargin() : m_Top(0), m_Left(0), m_Right(0), m_Bottom(0) { }
	// Constructs a margin with uniform space on all sides
	FMargin(int16 Uniform) : m_Top(Uniform), m_Left(Uniform), m_Right(Uniform), m_Bottom(Uniform) { }
	// Constructs a margin with horizontal and vertical space
	FMargin(int16 Horizontal, int16 Vertical) : m_Top(Vertical), m_Left(Horizontal), m_Right(Horizontal), m_Bottom(Vertical) { }
	// Constructs a margin with individual spacing
	FMargin(int16 Left, int16 Top, int16 Right, int16 Bottom) : m_Top(Top), m_Left(Left), m_Right(Right), m_Bottom(Bottom) { }

	int16 m_Top;
	int16 m_Left;
	int16 m_Right;
	int16 m_Bottom;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetLayout : public FClass
{
	F_CLASS_DECLARE(FWidgetLayout, FClass);

public:
	// Arrange all child widgets 
	virtual void ArrangeChildren() pure;
	// Set the space around child widgets
	virtual void SetMargin(const FMargin& Margin) { m_Margin = Margin; }
	// Set the space from the border to the first child widget
	virtual void SetPadding(const FMargin& Padding) { m_Padding = Padding; }

private:
	// The space around child widgets
	FMargin m_Margin;
	// The space from the border to the first child widget
	FMargin m_Padding;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

public:
	// Construct widget
	virtual bool Construct(const FPropertyTreeHashKey&);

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

	// Returns the widgets desired size
//	virtual ivec2 GetDesiredSize() pure;

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromFile(const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromPropertyTree(const FPropertyTreeHashKey& PropertyTree);

private:
	// Parent widget
	FWeakPtr<FWidget> m_Parent;
};
