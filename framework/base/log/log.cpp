// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/adt/string.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/mutex.h>
#include <framework/base/conc/thread.h>

static FMutex s_LogMutex;
static FArray<FLog::LCallback*> s_LogCallbacks;

// ----------------------------------------------------------------
// Function:	AddCallback
// Description: N/A
// ----------------------------------------------------------------
void FLog::AddCallback(LCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, s_LogMutex);
	s_LogCallbacks.PushBack(pCallback);
}

// ----------------------------------------------------------------
// Function:	RemoveCallback
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveCallback(LCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, s_LogMutex);
	s_LogCallbacks.Remove(pCallback);
}

// ----------------------------------------------------------------
// Function:	RemoveAllCallbacks
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveAllCallbacks()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, s_LogMutex);
	s_LogCallbacks.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	Print
// Description: N/A
// ----------------------------------------------------------------
void FLog::Print(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint(nullptr, pFormat, ArgList, &LCallback::OnPrint);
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
	InternalPrint("[INFO] ", pFormat, ArgList, &LCallback::OnInfo);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	DebugInfo
// Description: N/A
// ----------------------------------------------------------------
void FLog::DebugInfo(const char* pFormat, ...)
{
#ifdef F_CONFIG_DEBUG
	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[DEBUG] ", pFormat, ArgList, &LCallback::OnInfo);
	va_end(ArgList);
#endif
}

// ----------------------------------------------------------------
// Function:	Warning
// Description: N/A
// ----------------------------------------------------------------
void FLog::Warning(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[WARNING] ", pFormat, ArgList, &LCallback::OnWarning);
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
	InternalPrint("[ERROR] ", pFormat, ArgList, &LCallback::OnError);
	va_end(ArgList);

	if (FSystem::IsDebuggerPresent())
		F_BREAKPOINT;
}

// ----------------------------------------------------------------
// Function:	InternalPrint
// Description: N/A
// ----------------------------------------------------------------
void FLog::InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (LCallback::*pfnCallback)(FThreadID, const char*))
{
	F_CRITICAL_SECTION_SCOPE(FMutex, s_LogMutex);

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
	if (s_LogCallbacks.IsNonEmpty())
	{
		const int64 ThreadID = FSystem::GetCallingThreadID();

		for (int i = s_LogCallbacks.GetLength(); i--;)
		{
			if (!(s_LogCallbacks[i]->*pfnCallback)(ThreadID, pBuffer))
				return;
		}
	}

	FSystem::Trace(pBuffer);
}
