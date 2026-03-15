// ----------------------------------------------------------------
// File: ui_event.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include "ui_event.h"
#include "ui.h"

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FWidgetEventHandler::Clear()
{
	m_GlobalDelegate = FWidgetEventDelegate();
	m_EventCallbacks.Clear();
}

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FWidgetEventHandler::Register(const FStringHash& EventName, const FWidgetEvent::LDelegate& Delegate, bool bAsync)
{
	F_ASSERT_MSG(!m_GlobalDelegate.m_Delegate.IsValid(), "A global delegate already registered");

	FWidgetEventDelegate& rEventCallback = m_EventCallbacks[EventName.GetHash()];
	rEventCallback.m_bAsync = bAsync;
	rEventCallback.m_Delegate = Delegate;
}

// ----------------------------------------------------------------
// Function:	RegisterAll
// Description: N/A
// ----------------------------------------------------------------
void FWidgetEventHandler::RegisterAll(const FWidgetEvent::LDelegate& Delegate)
{
	F_ASSERT(m_EventCallbacks.IsEmpty());

	m_GlobalDelegate.m_bAsync = false;
	m_GlobalDelegate.m_Delegate = Delegate;
}

// ----------------------------------------------------------------
// Function:	FindDelegate
// Description: N/A
// ----------------------------------------------------------------
FWidgetEventDelegate* FWidgetEventHandler::FindDelegate(const FStringHash& EventName)
{
	if (m_GlobalDelegate.m_Delegate.IsValid())
		return &m_GlobalDelegate;

	auto It = m_EventCallbacks.Find(EventName.GetHash());
	if (It.IsValid())
		return &*It;
	else
		return nullptr;
}
