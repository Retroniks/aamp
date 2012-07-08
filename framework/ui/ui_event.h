// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_event.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/delegate.h>
#include <framework/base/adt/map.h>
#include "ui_widget.h"

class FStringHash;

typedef FDelegate1<const FSharedPtr<class FUIEvent>&> FUIDelegate;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIEvent : public FClass
{
	F_CLASS_DECLARE(FUIEvent, FClass);

public:
	FUIEvent(const FWeakPtr<FWidget>& Source) : m_Source(Source.Lock()) { }
	// Return the widget that emitted this event
	const FSharedPtr<FWidget>& GetSource() const { return m_Source; }

private:
	FSharedPtr<FWidget> m_Source;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIEventDispatcher
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIEventDispatcher : public FClass
{
	typedef FMap<uint32, FUIDelegate> LDelegateMap;

public:
	// Register a event
	void Register(const FStringHash& NameHash, const FUIDelegate&);
	// Invoke a event
	void Invoke(const FStringHash& NameHash, const FSharedPtr<FUIEvent>& Event);

private:
	LDelegateMap m_Events;
};
