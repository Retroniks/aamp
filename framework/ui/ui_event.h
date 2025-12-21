// ----------------------------------------------------------------
// File: ui_event.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/delegate.h>
#include <framework/base/container/flatmap.h>
#include "ui_widget.h"

class FStringHash;

// ----------------------------------------------------------------
// Class:		FWidgetEvent
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEvent : public FClass
{
	F_CLASS_DECLARE(FWidgetEvent, FClass);

public:
	typedef FDelegate2<FUserInterface*, const FSharedPtr<FWidgetEvent>&, bool> LDelegate;

	// Set event name
	void SetName(const FStringHash& Name) { m_Name = Name; }
	// Returns the event name
	const FStringHash& GetName() const { return m_Name; }

	// Set event source
	void SetSource(const FSharedPtr<FWidget>& Source) { m_Source = Source; }
	// Returns the widget that emitted this event
	const FSharedPtr<FWidget>& GetSource() const { return m_Source; }

private:
	FStringHash m_Name;
	FSharedPtr<FWidget> m_Source;
};

// ----------------------------------------------------------------
// Class:		FWidgetEventDelegate
// Description: N/A
// ----------------------------------------------------------------
struct FWidgetEventDelegate
{
	FWidgetEvent::LDelegate m_Delegate;
	bool m_bAsync;
};

// ----------------------------------------------------------------
// Class:		FWidgetEventHandler
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEventHandler : public FClass
{
public:
	typedef FFlatMap<uint32, FWidgetEventDelegate> LEventCallbackMap;

	// Clear all registered events
	void Clear();
	// Listen to an event
	void Register(const FStringHash& EventName, const FWidgetEvent::LDelegate&, bool bAsync = false);
	// Listen to all events
	void RegisterAll(const FWidgetEvent::LDelegate&);
	// Returns a matching delegate to an event name
	FWidgetEventDelegate* FindDelegate(const FStringHash& EventName);

private:
	LEventCallbackMap m_EventCallbacks;
	FWidgetEventDelegate m_GlobalDelegate;
};
