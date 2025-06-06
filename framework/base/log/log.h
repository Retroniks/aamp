// ----------------------------------------------------------------
// File: log.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <stdarg.h>

// ----------------------------------------------------------------
// Class:		FLog
// Description: Program wide logging
// ----------------------------------------------------------------
class FLog
{
public:
	class LCallback
	{
	public:
		virtual ~LCallback() { }
		virtual bool OnPrint(const char*) { return true; }
		virtual bool OnInfo(const char*) { return true; }
		virtual bool OnWarning(const char*) { return true; }
		virtual bool OnError(const char*) { return true; }
	};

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

	static void AddCallback(LCallback*);
	static void RemoveCallback(LCallback*);
	static void RemoveAllCallbacks();

private:
	static void InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (LCallback::*pfnCallback)(const char*), bool bAppendNewline);
};

// ----------------------------------------------------------------
// Class:		FScopeLog
// Description: N/A
// ----------------------------------------------------------------
class FScopeLog
{
public:
	FScopeLog(FLog::LCallback* pCallback) : m_pCallback(pCallback) { FLog::AddCallback(m_pCallback);  }
	~FScopeLog() { FLog::RemoveCallback(m_pCallback); }

private:
	FLog::LCallback* m_pCallback;
};