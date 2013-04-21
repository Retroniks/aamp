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
	FInvokeAsyncEventJob(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event, FWidgetEvent::LDelegate Delegate) : m_pUserInterface(pUI), m_Event(Event), m_Delegate(Delegate) { }
	// Run job
	virtual void operator () ()	{ m_Delegate(m_pUserInterface, m_Event); }

	FUserInterface* m_pUserInterface;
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
bool FWidgetEventHandler::Invoke(FUserInterface* pUI, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event)
{
	LEventMap::LIterator It = m_Events.Find(EventName);
	if (It)
	{
		if (It->m_bAsync)
		{
			// Call asynchronous
			FThreadPool* pThreadPool = pUI->GetThreadPool();
			FInvokeAsyncEventJob* pJob = FNew FInvokeAsyncEventJob(pUI, Event, It->m_Delegate);
			pThreadPool->ScheduleJob(pJob);
		}
		else
		{
			// Call immediately
			return (It->m_Delegate)(pUI, Event);
		}
	}

	return false;
}
