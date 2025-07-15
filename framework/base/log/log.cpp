// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>

static FMutex s_LogMutex;
static FArray<FLog::LCallback*> s_LogCallbacks;

// ----------------------------------------------------------------
// Function:	AddCallback
// Description: N/A
// ----------------------------------------------------------------
void FLog::AddCallback(LCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_LogCallbacks.PushBack(pCallback);
}

// ----------------------------------------------------------------
// Function:	RemoveCallback
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveCallback(LCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_LogCallbacks.Remove(pCallback);
}

// ----------------------------------------------------------------
// Function:	RemoveAllCallbacks
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveAllCallbacks()
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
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
	InternalPrint(nullptr, pFormat, ArgList, &LCallback::OnPrint, false);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	Info
// Description: N/A
// ----------------------------------------------------------------
void FLog::Info(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[INFO] ", pFormat, ArgList, &LCallback::OnInfo, true);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	DebugInfo
// Description: N/A
// ----------------------------------------------------------------
void FLog::DebugInfo(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

#ifdef F_DEBUG
	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[DEBUG] ", pFormat, ArgList, &LCallback::OnInfo, true);
	va_end(ArgList);
#endif
}

// ----------------------------------------------------------------
// Function:	Warning
// Description: N/A
// ----------------------------------------------------------------
void FLog::Warning(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[WARNING] ", pFormat, ArgList, &LCallback::OnWarning, true);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	Error
// Description: N/A
// ----------------------------------------------------------------
void FLog::Error(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[ERROR] ", pFormat, ArgList, &LCallback::OnError, true);
	va_end(ArgList);

	//if (FSystem::IsDebuggerPresent())
	//	F_ASSERT(false);
}

// ----------------------------------------------------------------
// Function:	FatalError
// Description: N/A
// ----------------------------------------------------------------
void FLog::FatalError(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[FATAL ERROR] ", pFormat, ArgList, &LCallback::OnError, true);
	va_end(ArgList);

	if (FSystem::IsDebuggerPresent())
		F_BREAKPOINT;
}

// ----------------------------------------------------------------
// Function:	InternalPrint
// Description: N/A
// ----------------------------------------------------------------
void FLog::InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (LCallback::*pfnCallback)(const char*), bool bAppendNewline)
{
	constexpr int BufferSize = 4096;
	constinit static char pBuffer[BufferSize];

	const int PrefixLength = pPrefix ? FMin(FStringTools::Length(pPrefix), BufferSize - 1) : 0;
	int iCursor = 0;

	F_CRITICAL_SECTION_SCOPE(s_LogMutex);

	// Make empty string
	pBuffer[0] = 0;

	// Prepend prefix
	if (pPrefix)
	{
		FStringTools::Concat(pBuffer, pPrefix, BufferSize - 1);
		iCursor += PrefixLength;
		iCursor += FStringTools::FormatArgList(pBuffer + PrefixLength, FMax(0, BufferSize - PrefixLength), pFormat, ArgList);
	}
	else
	{
		iCursor += FStringTools::FormatArgList(pBuffer, BufferSize, pFormat, ArgList);
	}

	// Append newline
	if (bAppendNewline)
	{
		if (iCursor < BufferSize - 1)
		{
			pBuffer[iCursor++] = '\n';
			pBuffer[iCursor++] = 0;
		}
		else
		{
			pBuffer[BufferSize - 2] = '\n';
			pBuffer[BufferSize - 1] = 0;
		}
	}

	// Print
	if (s_LogCallbacks.IsNonEmpty())
	{
		for (int i = s_LogCallbacks.GetNum(); i--;)
		{
			if (!(s_LogCallbacks[i]->*pfnCallback)(pBuffer))
				return;
		}
	}

	FSystem::Trace(pBuffer);
}
