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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEvent : public FClass
{
	F_CLASS_DECLARE(FWidgetEvent, FClass);

public:
	typedef FDelegate1<const FSharedPtr<FWidgetEvent>&> LDelegate;

	// Construct event
	FWidgetEvent(const FWeakPtr<FWidget>& Source) : m_Source(Source.Lock()) { }
	// Return the widget that emitted this event
	const FSharedPtr<FWidget>& GetSource() const { return m_Source; }

private:
	FSharedPtr<FWidget> m_Source;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetEventDispatcher
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEventDispatcher : public FClass
{
	typedef FMap<uint32, FWidgetEvent::LDelegate> LDelegateMap;

public:
	// Register a event
	void Register(const FStringHash& NameHash, const FWidgetEvent::LDelegate&);
	// Invoke a event
	bool Invoke(const FStringHash& NameHash, const FSharedPtr<FWidgetEvent>& Event);

private:
	LDelegateMap m_Events;
};
