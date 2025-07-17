// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>

static FMutex s_LogMutex;
static FArray<FLogger*> s_Loggers;

// ----------------------------------------------------------------
// Function:	AddLogger
// Description: N/A
// ----------------------------------------------------------------
void FLog::AddLogger(FLogger* pLogger)
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_Loggers.PushBack(pLogger);
}

// ----------------------------------------------------------------
// Function:	RemoveLogger
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveLogger(FLogger* pLogger)
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_Loggers.Remove(pLogger);
}

// ----------------------------------------------------------------
// Function:	RemoveAllLoggers
// Description: N/A
// ----------------------------------------------------------------
void FLog::RemoveAllLoggers()
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_Loggers.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	Print
// Description: N/A
// ----------------------------------------------------------------
void FLog::Print(const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint(nullptr, pFormat, ArgList, &FLogger::OnPrint, false);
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
	InternalPrint("[INFO] ", pFormat, ArgList, &FLogger::OnInfo, true);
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
	InternalPrint("[DEBUG] ", pFormat, ArgList, &FLogger::OnInfo, true);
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
	InternalPrint("[WARNING] ", pFormat, ArgList, &FLogger::OnWarning, true);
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
	InternalPrint("[ERROR] ", pFormat, ArgList, &FLogger::OnError, true);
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
	InternalPrint("[FATAL ERROR] ", pFormat, ArgList, &FLogger::OnError, true);
	va_end(ArgList);

	if (FSystem::IsDebuggerPresent())
		F_BREAKPOINT;
}

// ----------------------------------------------------------------
// Function:	InternalPrint
// Description: N/A
// ----------------------------------------------------------------
void FLog::InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (FLogger::*pfnLogger)(const char*), bool bAppendNewline)
{
	constexpr int BufferSize = 4096;
	constinit thread_local char pBuffer[BufferSize];

	const int PrefixLength = pPrefix ? FMin(FStringTools::Length(pPrefix), BufferSize - 1) : 0;
	int iCursor = 0;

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

	// Logger Loggers
	{
		F_CRITICAL_SECTION_SCOPE(s_LogMutex);
		if (s_Loggers.IsNonEmpty())
		{
			for (int i = s_Loggers.GetNum(); i--;)
			{
				if (!(s_Loggers[i]->*pfnLogger)(pBuffer))
				{
					// Line was filtered out by this logger
					return;
				}
			}
		}
	}

	// System trace
	FSystem::Trace(pBuffer);
}
