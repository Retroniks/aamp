// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/propertytree.h>
#include <framework/base/math/vec2.h>

class FCanvas;
class FString;
class FInputState;
class FInputEvent;
class FInputEventScanCode;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetLayout : public FClass
{
	F_CLASS_DECLARE(FWidgetLayout, FClass);

public:
	// Arrange all child widgets 
	virtual void ArrangeChildren() pure;	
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
	virtual void Construct(const FPropertyTreeHashKey&);

	// Paint this widget
	virtual void OnPaint(FCanvas* pCanvas, int Layer) { }
	// Returns true if the widget consider itself hit, otherwise false
	virtual bool OnHitTest(const ivec2& LocalPosition);

	// Called when text is typed
	virtual void OnKeyboardType(const FInputState&, const FInputEvent&, const FString&) { }
	// Called when a key is pressed which is not considered as text input
	virtual void OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(const FInputState&) { }
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FInputState&) { }
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) { return false; }
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDblClick(const FInputState& InputState, int Button)	{ return OnMouseClick(InputState, Button); }
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FInputState&, int Button) { return false; }
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FInputState&) { return false; }
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(const FInputState&, int Delta) { return false; }


	virtual ivec2 GetDesiredSize() pure;

private:
	// Rectaungular size
	ivec2 m_Size;
	// Parent widget
	FWeakPtr<FWidget> m_Parent:
};
