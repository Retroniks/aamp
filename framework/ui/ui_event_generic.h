// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_event_generic.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "ui_event.h"

class FInputEvent;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetEvent_Click
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEvent_Click : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Click, FWidgetEvent);

public:
	FWidgetEvent_Click(const FSharedPtr<FWidget>& Source, bool bPress) : FWidgetEvent(Source), m_bPress(bPress) { }

	// Returns whether the this event was triggered by a press or not
	bool IsPress() const { return m_bPress; }

private:
	bool m_bPress;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetEvent_Input
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEvent_Input : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Input, FWidgetEvent);

public:
	FWidgetEvent_Input(const FSharedPtr<FWidget>& Source, const FInputEvent& InputEvent) : FWidgetEvent(Source), m_rInputEvent(InputEvent) { }

	// Returns the input event
	const FInputEvent& GetInputEvent() const { return m_rInputEvent; }

private:
	const FInputEvent& m_rInputEvent;
};
