// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_event.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/hash.h>
#include "ui_event.h"
#include "ui.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Register
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FWidgetEventHandler::Register(const FStringHash& EventName, const FWidgetEvent::LDelegate& Delegate)
{
	m_Events[EventName] = Delegate;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Invoke
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWidgetEventHandler::Invoke(FUserInterface* pUserInterface, const FArrangedWidget& ArrangedOwner, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event)
{
	LDelegateMap::LIterator It = m_Events.Find(EventName);
	if (It && (*It)(ArrangedOwner, Event))
		return true;

	return false;
}
