// ----------------------------------------------------------------
// File: tracelog.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/adt/string.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/adt/array.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/mutex.h>

static FMutexReentrant g_LogMutex;
static FArray<FLog::LCallback*> g_TraceCallbacks;

// ----------------------------------------------------------------
// Function:	AddCallback
// Description: N/A
// ----------------------------------------------------------------
void FLog::AddCallback(LCallback* pCallback)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);
	g_TraceCallbacks.PushBack(pCallback);
}

// ----------------------------------------------------------------
// Function:	RemoveCallback
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveCallback(LCallback* pCallback)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);
	g_TraceCallbacks.RemoveSwap(pCallback);
}

// ----------------------------------------------------------------
// Function:	RemoveAllCallbacks
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveAllCallbacks()
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);
	g_TraceCallbacks.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	OnTrace
// Description: N/A
// ----------------------------------------------------------------
void FLog::OnTrace(const char* pMsg)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);

	for (int i = g_TraceCallbacks.GetLength(); i--;)
		g_TraceCallbacks[i]->OnTrace(pMsg);
}

// ----------------------------------------------------------------
// Function:	Print
// Description: N/A
// ----------------------------------------------------------------
void FLog::Print(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	Print(nullptr, pFormat, ArgList);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	Info
// Description: N/A
// ----------------------------------------------------------------
void FLog::Info(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	Print("[INFO] ", pFormat, ArgList);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	DebugInfo
// Description: N/A
// ----------------------------------------------------------------
void FLog::DebugInfo(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	Print("[DEBUG] ", pFormat, ArgList);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	Warning
// Description: N/A
// ----------------------------------------------------------------
void FLog::Warning(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	Print("[WARNING] ", pFormat, ArgList);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	Error
// Description: N/A
// ----------------------------------------------------------------
void FLog::Error(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	Print("[ERROR] ", pFormat, ArgList);
	va_end(ArgList);

	F_BREAKPOINT;
}

// ----------------------------------------------------------------
// Function:	Print
// Description: N/A
// ----------------------------------------------------------------
void FLog::Print(const char* pPrefix, const char* pFormat, va_list ArgList)
{
	F_SCOPE_LOCK_MUTEX(g_LogMutex);

	const int BufferSize = 4096;
	static char pBuffer[BufferSize];

	// Make empty string
	pBuffer[0] = 0;

	// Prepend prefix
	if (pPrefix)
	{
		const int nPrefixLength = FStringTools::Length(pPrefix);
		FStringTools::Concat(pBuffer, pPrefix, BufferSize);
		FStringTools::FormatArgList(pBuffer + nPrefixLength, BufferSize - nPrefixLength, pFormat, ArgList);
	}
	else
	{
		FStringTools::FormatArgList(pBuffer, BufferSize, pFormat, ArgList);
	}

	// Print
	FSystem::Trace(pBuffer);

	for (int i = g_TraceCallbacks.GetLength(); i--;)
		g_TraceCallbacks[i]->OnTrace(pBuffer);
}
