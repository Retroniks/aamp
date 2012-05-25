// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_eventimpl.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "ui_event.h"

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
