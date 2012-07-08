// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_eventimpl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "ui_event.h"

class FInputEvent;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIClickEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIClickEvent : public FUIEvent
{
	F_CLASS_DECLARE(FUIClickEvent, FUIEvent);

public:
	FUIClickEvent(const FWeakPtr<FWidget>& Source, bool bDown) : FUIEvent(Source), m_bDown(bDown) { }

	bool IsDown() const { return m_bDown; }

private:
	bool m_bDown;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIInputEvent : public FUIEvent
{
	F_CLASS_DECLARE(FUIInputEvent, FUIEvent);

public:
	FUIInputEvent(const FWeakPtr<FWidget>& Source, const FInputEvent& InputEvent) : FUIEvent(Source), m_rInputEvent(InputEvent) { }

	const FInputEvent& GetInputEvent() const { return m_rInputEvent; }

private:
	const FInputEvent& m_rInputEvent;
};
