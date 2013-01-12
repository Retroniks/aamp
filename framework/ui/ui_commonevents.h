// ----------------------------------------------------------------
// File: ui_commonevents.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "ui_event.h"

class FInputEvent;

// ----------------------------------------------------------------
// Class:		FWidgetEvent_Parameter
// Description: Event with a single parameter
// ----------------------------------------------------------------
template <typename T>
class FWidgetEvent_Parameter : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Parameter, FWidgetEvent);

public:
	FWidgetEvent_Parameter(const T& Parameter) : m_Parameter(Parameter) { }

	// Returns whether the this event was triggered by a press or not
	const T& GetParameter() const { return m_Parameter; }

private:
	T m_Parameter;
};

// ----------------------------------------------------------------
// Class:		FWidgetEvent_Click
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEvent_Click : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Click, FWidgetEvent);

public:
	FWidgetEvent_Click(bool bPress) : m_bPress(bPress) { }

	// Returns whether the this event was triggered by a press or not
	bool IsPress() const { return m_bPress; }

private:
	bool m_bPress;
};

// ----------------------------------------------------------------
// Class:		FWidgetEvent_Input
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEvent_Input : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Input, FWidgetEvent);

public:
	FWidgetEvent_Input(const FInputEvent& InputEvent) : m_rInputEvent(InputEvent) { }

	// Returns the input event
	const FInputEvent& GetInputEvent() const { return m_rInputEvent; }

private:
	const FInputEvent& m_rInputEvent;
};
