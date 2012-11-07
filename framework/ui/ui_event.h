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
	typedef FDelegate2<const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&, bool> LDelegate;

	FWidgetEvent() : m_pSource(nullptr) { }

	// Set event source
	void SetSource(const FArrangedWidget* pSource) { m_pSource = pSource; }
	// Returns the arranged form of the widget that emitted this event
	const FArrangedWidget& GetSource() const { return *m_pSource; }
	// Return the widget that emitted this event
	FSharedPtr<FWidget> GetSourceWidget() const { return m_pSource->GetWidget()->GetThis(); }

private:
	FArrangedWidget const* m_pSource;
	FArrangedWidget const* m_pOwner;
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
	void Register(const FStringHash& EventName, const FWidgetEvent::LDelegate&);
	// Invoke a event
	bool Invoke(FUserInterface* pUserInterface, const FArrangedWidget& ArrangedOwner, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event);

private:
	LDelegateMap m_Events;
};
