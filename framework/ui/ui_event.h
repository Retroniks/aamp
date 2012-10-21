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
	FWidgetEvent(const FArrangedWidget& Source) : m_pSource(&Source) { }
	// Return the widget that emitted this event
	FSharedPtr<FWidget> GetSource() const { return m_pSource->GetWidget()->GetThis(); }
	// Returns the arranged form of the widget that emitted this event
	const FArrangedWidget& GetArrangedSource() const { return *m_pSource; }

private:
	FArrangedWidget const* m_pSource;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetEventHandler
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEventHandler : public FClass
{
	typedef FMap<uint32, FWidgetEvent::LDelegate> LDelegateMap;

public:
	// Register a event
	void Register(const FStringHash& NameHash, const FWidgetEvent::LDelegate&);
	// Invoke a event
	bool Invoke(const FStringHash& NameHash, const FSharedPtr<FWidgetEvent>& Event, FUserInterface* pUserInterface);

private:
	LDelegateMap m_Events;
};
