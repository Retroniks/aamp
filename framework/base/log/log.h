// ----------------------------------------------------------------
// File: log.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <stdarg.h>

class FString;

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
		virtual bool OnPrint(FThreadID, const char*) { return true; }
		virtual bool OnInfo(FThreadID, const char*) { return true; }
		virtual bool OnWarning(FThreadID, const char*) { return true; }
		virtual bool OnError(FThreadID, const char*) { return true; }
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

	static void AddCallback(LCallback*);
	static void RemoveCallback(LCallback*);
	static void RemoveAllCallbacks();

private:
	static void InternalPrint(const char* pPrefix, const char* pFormat, va_list ArgList, bool (LCallback::*pfnCallback)(FThreadID, const char*));
};
