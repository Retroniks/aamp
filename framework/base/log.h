// ----------------------------------------------------------------
// File: tracelog.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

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
		virtual void OnTrace(const char*) pure;
		//virtual void OnWarning(const char*) pure;
	};

	// TBA
	static void Print(const char* pFormat, ...);
	// TBA
	static void Info(const char* pFormat, ...);
	// TBA
	static void DebugInfo(const char* pFormat, ...);
	// TBA
	static void Warning(const char* pFormat, ...);
	// TBA
	static void Error(const char* pFormat, ...);

	static void AddCallback(LCallback*);
	static void RemoveCallback(LCallback*);
	static void RemoveAllCallbacks();
	static void OnTrace(const char*);

private:
	// TBA
	static void Print(const char* pPrefix, const char* pFormat, va_list ArgList);
};
