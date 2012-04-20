// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_widget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/class.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

public:

	// Returns true if the widget consider itself hit, otherwise false
	virtual bool OnHitTest(const ivec2& LocalPosition);

	// 
	virtual void OnKeyboardType(const FInputState&, const FInputEvent&, const FString&) { }
	// 
	virtual void OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	// 
	virtual void OnMouseEnter(const FInputState&) { }
	// 
	virtual void OnMouseLeave(const FInputState&) { }
	// 
	virtual bool OnMouseClick(const FInputState&, int Button) { return false; }
	// 
	virtual bool OnMouseDblClick(const FInputState& InputState, int Button)	{ return OnMouseClick(InputState, Button); }
	// 
	virtual bool OnMouseRelease(const FInputState&, int Button) { return false; }
	// 
	virtual bool OnMouseMove(const FInputState&) { return false; }
	// 
	virtual bool OnMouseWheel(const FInputState&, int Delta) { return false; }

private:
	// Size of this widget
	ivec2 m_Size;
};
