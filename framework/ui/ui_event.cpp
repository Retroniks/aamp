// ----------------------------------------------------------------
// File: ui_event.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include <framework/base/time/timer.h>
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
	FInvokeAsyncEventJob(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event, FWidgetEvent::LDelegate Delegate) : m_pUI(pUI), m_Event(Event), m_Delegate(Delegate) { }
	// Run job
	virtual void operator () ()	{ m_Delegate(m_pUI, m_Event); }

	FUserInterface* m_pUI;
	FSharedPtr<FWidgetEvent> m_Event;
	FWidgetEvent::LDelegate m_Delegate;
};

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FWidgetEventHandler::Register(const FStringHash& EventName, const FWidgetEvent::LDelegate& Delegate, bool bAsync)
{
	LEventCallback& rEventCallback = m_EventCallbacks[EventName];
	rEventCallback.m_bAsync = bAsync;
	rEventCallback.m_Delegate = Delegate;
}

// ----------------------------------------------------------------
// Function:	Invoke
// Description: N/A
// ----------------------------------------------------------------
bool FWidgetEventHandler::Invoke(FUserInterface* pUI, const FStringHash& EventName, const FSharedPtr<FWidgetEvent>& Event)
{
	LEventCallbackMap::LIterator It = m_EventCallbacks.Find(EventName);
	if (It)
	{
		if (It->m_bAsync)
		{
			// Call asynchronous
			FThreadPool* pThreadPool = pUI->GetThreadPool();
			FInvokeAsyncEventJob* pJob = FNew FInvokeAsyncEventJob(pUI, Event, It->m_Delegate);
			pThreadPool->ScheduleJob(pJob);

			return true;
		}
		else if (FSystem::ThreadGetCallingHandle() != pUI->GetThreadHandle())
		{
			F_BREAKPOINT;
		}
		else
		{
#ifndef F_CONFIG_RELEASE
			FTimer Timer;
			Timer.Start();
#endif

			// Call immediately
			bool bReturnValue = (It->m_Delegate)(pUI, Event);

#ifndef F_CONFIG_RELEASE
			const fp32 ElapsedMsec = (fp32)Timer.Stop() * 1000.0f;
			if (ElapsedMsec > 10.0f)
				FTraceMessage("[UI] Event '%s' took %f ms to execute, consider making the event asynchronous\n", EventName.GetString().GetPtr(), ElapsedMsec);
#endif

			return bReturnValue;
		}
	}

	return false;
}
