// ----------------------------------------------------------------
// File: ui_event.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/map.h>
#include <framework/base/adt/delegate.h>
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

	// Set event source
	void SetSource(const FSharedPtr<FWidget>& Source) { m_Source = Source; }
	// Returns the widget that emitted this event
	const FSharedPtr<FWidget>& GetSource() const { return m_Source; }

private:
	FSharedPtr<FWidget> m_Source;
};

// ----------------------------------------------------------------
// Class:		FWidgetEventHandler
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEventHandler : public FClass
{
	struct LEventCallback
	{
		FWidgetEvent::LDelegate m_Delegate;
		bool m_bAsync;
	};

	typedef FMap<uint32, LEventCallback> LEventCallbackMap;

public:
	// Register an event
	void Register(const FStringHash& EventName, const FWidgetEvent::LDelegate&, bool bAsync = false);
	// Invoke an event
	bool Invoke(FUserInterface* pUI, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event);

private:
	LEventCallbackMap m_EventCallbacks;
};
