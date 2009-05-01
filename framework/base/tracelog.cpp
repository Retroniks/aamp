// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: tracelog.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/shared_ptr.h>
#include "tracelog.h"

using namespace NFramework;

namespace
{
	NFramework::CMutex g_LogMutex;
	NFramework::TArray< TSharedPtr<CTraceLog::CTraceCallback> > g_TraceCallbacks;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Attach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CTraceLog::Attach(const TSharedPtr<CTraceCallback> &Logger)
{
	F_SCOPEMUTEXLOCK(g_LogMutex);
	g_TraceCallbacks.PushBack(Logger);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Detach
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CTraceLog::Detach(const TSharedPtr<CTraceCallback> &Logger)
{
	F_SCOPEMUTEXLOCK(g_LogMutex);
	g_TraceCallbacks.Remove(Logger);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		DetachAll
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CTraceLog::DetachAll()
{
	F_SCOPEMUTEXLOCK(g_LogMutex);
	g_TraceCallbacks.ClearAndDeallocate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnTrace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CTraceLog::OnTrace(const char *pMsg)
{
	F_SCOPEMUTEXLOCK(g_LogMutex);

	for (int i = g_TraceCallbacks.GetSize(); i--;)
		g_TraceCallbacks[i]->OnTrace(pMsg);
}
