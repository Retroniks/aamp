// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_eventdispatcher.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/function.h>
#include <framework/base/adt/map.h>
#include "ui_widget.h"
#include "ui_event.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIEventDispatcher
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIEventDispatcher : public FClass
{
	typedef FDelegate1< FSharedPtr<FUIEvent> > LDelegate;
	typedef FMap<uint32, LDelegate> LEventDelegateMap;

private:
	void Register(uint32 NameHash, const LDelegate&);
	void Invoke(uint32 NameHash, FUIEvent* pEvent);

private:
	LEventDelegateMap m_Events;
};

void FUIEventDispatcher::Register(uint32 NameHash, const LDelegate& Delegate)
{
	m_Events[NameHash] = Delegate;
}

void FUIEventDispatcher::Invoke(uint32 NameHash, FUIEvent* pEvent)
{
	FSharedPtr<FUIEvent> Event(pEvent);

	LEventDelegateMap::LIterator It = m_Events.Find(NameHash);
	if (It)
		(*It)(Event);
}
