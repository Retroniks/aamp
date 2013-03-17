// ----------------------------------------------------------------
// File: ui_event.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include "ui_event.h"
#include "ui.h"

// ----------------------------------------------------------------
// Class:		FInvokeAsyncEventJob
// Description: N/A
// ----------------------------------------------------------------
class FInvokeAsyncEventJob : public FThreadPoolJob
{
public:
	// Construct job
	FInvokeAsyncEventJob(const FArrangedWidget& ArrangedWidget, const FSharedPtr<FWidgetEvent>& Event, FWidgetEvent::LDelegate Delegate) : m_ArrangedWidget(ArrangedWidget), m_Event(Event), m_Delegate(Delegate) { }
	// Run job
	virtual void operator () ()	{ m_Delegate(m_ArrangedWidget, m_Event); }

	const FArrangedWidget& m_ArrangedWidget;
	FSharedPtr<FWidgetEvent> m_Event;
	FWidgetEvent::LDelegate m_Delegate;
};

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FWidgetEventHandler::Register(const FStringHash& EventName, const FWidgetEvent::LDelegate& Delegate, bool bAsync)
{
	LEventCallback& rEventCallback = m_Events[EventName];
	rEventCallback.m_bAsync = bAsync;
	rEventCallback.m_Delegate = Delegate;
}

// ----------------------------------------------------------------
// Function:	Invoke
// Description: N/A
// ----------------------------------------------------------------
bool FWidgetEventHandler::Invoke(const FArrangedWidget& ArrangedOwner, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event)
{
	LEventMap::LIterator It = m_Events.Find(EventName);
	if (It)
	{
		if (It->m_bAsync)
		{
			// Call asynchronous
			FThreadPool* pThreadPool = ArrangedOwner.GetUserInterface()->GetThreadPool();
			FInvokeAsyncEventJob* pJob = FNew FInvokeAsyncEventJob(ArrangedOwner, Event, It->m_Delegate);
			pThreadPool->ScheduleJob(pJob);
		}
		else
		{
			// Call immediately
			return (It->m_Delegate)(ArrangedOwner, Event);
		}
	}

	return false;
}
