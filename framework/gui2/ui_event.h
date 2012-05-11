// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_event.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "ui_widget.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIEvent : public FClass
{
	F_CLASS_DECLARE(FUIEvent, FClass);

public:
	FUIEvent(const FSharedPtr<FWidget>& Source) : m_Source(Source) { }

	// Return the widget that emitted this event
	const FSharedPtr<FWidget>& GetSource() const { return m_Source; }

private:
	FSharedPtr<FWidget> m_Source;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIEventClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIEventClick : public FUIEvent
{
	F_CLASS_DECLARE(FUIEventClick, FUIEvent);

public:
	FUIEventClick(const FSharedPtr<FWidget>& Source, bool bDown) : FUIEvent(Source), m_bDown(bDown) { }

	bool IsDown() const { return m_bDown; }

private:
	bool m_bDown;
};
