// ----------------------------------------------------------------
// File: log.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <stdarg.h>

// ----------------------------------------------------------------
// Class:		FLogger
// Description: Logger base class
// ----------------------------------------------------------------
class FLogger
{
public:
	virtual ~FLogger() { }
	virtual bool OnPrint(const char*) { return true; }
	virtual bool OnInfo(const char*) { return true; }
	virtual bool OnWarning(const char*) { return true; }
	virtual bool OnError(const char*) { return true; }
};

// ----------------------------------------------------------------
// Class:		FLog
// Description: Program wide logging
// ----------------------------------------------------------------
class FLog
{
public:
	// Log text
	static void Print(const char* pFormat, ...);
	// Log info
	static void Info(const char* pFormat, ...);
	// Log info in debug builds
	static void DebugInfo(const char* pFormat, ...);
	// Log warning
	static void Warning(const char* pFormat, ...);
	// Log error
	static void Error(const char* pFormat, ...);
	// Log error with condition
	static void ErrorIf(bool bCondition, const char* pFormat, ...) { if (bCondition) Error(pFormat); }
	// Log fatal error
	static void FatalError(const char* pFormat, ...);
	// Log fatal error with condition
	static void FatalErrorIf(bool bCondition, const char* pFormat, ...) { if (bCondition) FatalError(pFormat); }

	// Add logger
	static void AddLogger(FLogger*);
	// Remove logger
	static void RemoveLogger(FLogger*);
	// Remove all added loggers
	static void RemoveAllLoggers();

private:
	static void InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (FLogger::*pfnCallback)(const char*), bool bAppendNewline);
};

// ----------------------------------------------------------------
// Class:		FScopeLogger
// Description: N/A
// ----------------------------------------------------------------
class FScopeLogger
{
public:
	FScopeLogger() = delete;
	FScopeLogger(FScopeLogger&&) = delete;
	FScopeLogger(const FScopeLogger&) = delete;
	FScopeLogger(FLogger* pLogger) : m_pLogger(pLogger) { FLog::AddLogger(m_pLogger);  }
	~FScopeLogger() { FLog::RemoveLogger(m_pLogger); }

private:
	FLogger* m_pLogger;
};
