// ----------------------------------------------------------------
// File: tracelog.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/adt/smartptr.h>
#include <framework/base/adt/array.h>
#include <framework/base/conc/mutex.h>
#include "tracelog.h"

static FMutexReentrant g_LogMutex;
static FArray< FSharedPtr<FTraceLog::FTraceCallback> > g_TraceCallbacks;

// ----------------------------------------------------------------
// Function:	Attach
// Description: N/A
// ----------------------------------------------------------------
void FTraceLog::Attach(const FSharedPtr<FTraceCallback>& Logger)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);
	g_TraceCallbacks.PushBack(Logger);
}

// ----------------------------------------------------------------
// Function:	Detach
// Description: N/A
// ----------------------------------------------------------------
void FTraceLog::Detach(const FSharedPtr<FTraceCallback>& Logger)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);
	g_TraceCallbacks.RemoveSwap(Logger);
}

// ----------------------------------------------------------------
// Function:	DetachAll
// Description: N/A
// ----------------------------------------------------------------
void FTraceLog::DetachAll()
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);
	g_TraceCallbacks.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	OnTrace
// Description: N/A
// ----------------------------------------------------------------
void FTraceLog::OnTrace(const char* pMsg)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);

	for (int i = g_TraceCallbacks.GetLength(); i--;)
		g_TraceCallbacks[i]->OnTrace(pMsg);
}
