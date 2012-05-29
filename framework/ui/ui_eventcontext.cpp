// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_eventcontext.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/hash.h>
#include "ui_eventcontext.h"
#include "ui_event.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InvokeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FEventContext::InvokeEvent(const FStringHash& NameHash, FUIEvent* pEvent)
{
	FArrangedWidget* pArrangedWidget = m_pArrangedWidget;
	FUIEventDispatcher* pEventDispatcher = 0x0;

	// Find the first event dispatcher by searching upwards
	while (pArrangedWidget && !(pEventDispatcher = pArrangedWidget->m_pWidget->GetEventDispatcher()))
		pArrangedWidget = pArrangedWidget->m_pParent;

	FSharedPtr<FUIEvent> Event(pEvent);

	if (pEventDispatcher)
		pEventDispatcher->Invoke(NameHash, Event);
}
