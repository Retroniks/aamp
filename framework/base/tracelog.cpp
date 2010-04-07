// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: tracelog.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/smartptr.h>
#include "tracelog.h"

namespace
{
	CMutex g_LogMutex;
	FArray< FSharedPtr<CTraceLog::CTraceCallback> > g_TraceCallbacks;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Attach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTraceLog::Attach(const FSharedPtr<CTraceCallback> &Logger)
{
	F_LOCK(g_LogMutex);
	g_TraceCallbacks.PushBack(Logger);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Detach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTraceLog::Detach(const FSharedPtr<CTraceCallback> &Logger)
{
	F_LOCK(g_LogMutex);
	g_TraceCallbacks.Remove(Logger);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DetachAll
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTraceLog::DetachAll()
{
	F_LOCK(g_LogMutex);
	g_TraceCallbacks.ClearAndDeallocate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnTrace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTraceLog::OnTrace(const char *pMsg)
{
	F_LOCK(g_LogMutex);

	for (int i = g_TraceCallbacks.GetSize(); i--;)
		g_TraceCallbacks[i]->OnTrace(pMsg);
}
