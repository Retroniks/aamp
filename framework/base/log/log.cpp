// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstdarg>
#include <framework/base/container/string.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>

static FMutex s_LogMutex;
static FArray<FLogger*> s_Loggers;

// ----------------------------------------------------------------
// Function:	InternalPrint
// Description:	N/A
// ----------------------------------------------------------------
static void InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (FLogger::* pfnLogger)(const char*), bool bAppendNewline)
{
	constexpr int BufferSize = 4096;
	constinit thread_local char aBuffer[BufferSize];

	const int PrefixLength = pPrefix ? FMin(FStringTools::Length(pPrefix), BufferSize - 1) : 0;
	int Cursor = 0;

	// Make empty string
	aBuffer[0] = 0;

	// Prepend prefix and format string
	if (pPrefix)
	{
		FStringTools::Concat(aBuffer, pPrefix, BufferSize - 1);
		Cursor += PrefixLength;
		Cursor += FStringTools::FormatArgList(aBuffer + PrefixLength, FMax(0, BufferSize - PrefixLength), pFormat, ArgList);
	}
	else
	{
		Cursor += FStringTools::FormatArgList(aBuffer, BufferSize, pFormat, ArgList);
	}

	// Append newline
	if (bAppendNewline)
	{
		if (Cursor < BufferSize - 1)
		{
			aBuffer[Cursor++] = '\n';
			aBuffer[Cursor] = 0;
		}
		else
		{
			// Overwrite last two characters
			aBuffer[BufferSize - 2] = '\n';
			aBuffer[BufferSize - 1] = 0;

			// Ensure truncation flag is set
			Cursor++;
		}
	}

	const bool bTruncated = Cursor >= BufferSize;
	const int Length = FMin(Cursor, BufferSize - 1);

	// Process loggers
	{
		F_CRITICAL_SECTION_SCOPE(s_LogMutex);
		if (s_Loggers.IsNonEmpty())
		{
			for (int i = s_Loggers.GetNum(); i--;)
			{
				if (!(s_Loggers[i]->*pfnLogger)(aBuffer))
				{
					// Line was filtered out by this logger
					return;
				}
			}
		}
	}

	// System trace
	FPlatform::Trace(aBuffer, Length);

	// Warn if log message was truncated
	if (bTruncated)
		FLog::Warning("Previous log message truncated");
}

// ----------------------------------------------------------------
// Function:	AddLogger
// Description:	N/A
// ----------------------------------------------------------------
void FLog::AddLogger(FLogger* pLogger)
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_Loggers.PushBack(pLogger);
}

// ----------------------------------------------------------------
// Function:	RemoveLogger
// Description:	N/A
// ----------------------------------------------------------------
void FLog::RemoveLogger(FLogger* pLogger)
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_Loggers.Remove(pLogger);
}

// ----------------------------------------------------------------
// Function:	RemoveAllLoggers
// Description:	N/A
// ----------------------------------------------------------------
void FLog::RemoveAllLoggers()
{
	F_CRITICAL_SECTION_SCOPE(s_LogMutex);
	s_Loggers.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	Print
// Description:	N/A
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FLog::DebugInfo(F_UNUSED const char* pFormat, ...)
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FLog::Error(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[ERROR] ", pFormat, ArgList, &FLogger::OnError, true);
	va_end(ArgList);

	//if (FPlatform::IsDebuggerPresent())
	//	F_ASSERT(false);
}

// ----------------------------------------------------------------
// Function:	FatalError
// Description:	N/A
// ----------------------------------------------------------------
void FLog::FatalError(const char* pFormat, ...)
{
	F_ASSERT_MSG(FStringTools::Find(pFormat, '\n') == F_STRING_INVALID_POSITION, "Newlines not allowed");

	va_list ArgList;
	va_start(ArgList, pFormat);
	InternalPrint("[FATAL ERROR] ", pFormat, ArgList, &FLogger::OnError, true);
	va_end(ArgList);

	if (FPlatform::IsDebuggerPresent())
		F_BREAKPOINT;
}
