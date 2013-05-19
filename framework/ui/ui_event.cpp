// ----------------------------------------------------------------
// File: ui_event.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include "ui_event.h"
#include "ui.h"

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FWidgetEventHandler::Register(const FStringHash& EventName, const FWidgetEvent::LDelegate& Delegate, bool bAsync)
{
	FWidgetEventDelegate& rEventCallback = m_EventCallbacks[EventName];
	rEventCallback.m_bAsync = bAsync;
	rEventCallback.m_Delegate = Delegate;
}

// ----------------------------------------------------------------
// Function:	FindDelegate
// Description: N/A
// ----------------------------------------------------------------
FWidgetEventDelegate* FWidgetEventHandler::FindDelegate(const FStringHash& EventName)
{
	auto It = m_EventCallbacks.Find(EventName);
	if (It)
		return &*It;
	else
		return nullptr;
}
