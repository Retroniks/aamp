// ----------------------------------------------------------------
// File: ui_commonevents.h
//
// Copyright (C) Marcus Buretorp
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

	// Returns the parameter
	const T& GetParameter() const { return m_Parameter; }

private:
	T m_Parameter;
};

// ----------------------------------------------------------------
// Class:		FWidgetEvent_Parameters2
// Description: Event with two parameters
// ----------------------------------------------------------------
template <typename T0, typename T1>
class FWidgetEvent_Parameters2 : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Parameters2, FWidgetEvent);

public:
	FWidgetEvent_Parameters2(const T0& Parameter0, const T1& Parameter1) : m_Parameter0(Parameter0), m_Parameter1(Parameter1) { }

	// Returns parameter 0
	const T0& GetParameter0() const { return m_Parameter0; }
	// Returns parameter 1
	const T1& GetParameter1() const { return m_Parameter1; }

private:
	T0 m_Parameter0;
	T1 m_Parameter1;
};

// ----------------------------------------------------------------
// Class:		FWidgetEvent_Click
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEvent_Click : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_Click, FWidgetEvent);

public:
	FWidgetEvent_Click(bool bPress, int Button) : m_bPress(bPress), m_Button(Button) { }

	// Returns whether the this event was triggered by a press or not
	bool IsPress() const { return m_bPress; }
	// Returns the button
	int GetButton() const { return m_Button; }

private:
	bool m_bPress;
	int m_Button;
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
