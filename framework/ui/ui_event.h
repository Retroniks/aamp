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

	typedef FMap<uint32, LEventCallback> LEventMap;

public:
	// Register an event
	void Register(const FStringHash& EventName, const FWidgetEvent::LDelegate&, bool bAsync = false);
	// Invoke an event
	bool Invoke(const FArrangedWidget& ArrangedOwner, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event);

private:
	LEventMap m_Events;
};
