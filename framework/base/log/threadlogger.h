// ----------------------------------------------------------------
// File: threadlogger.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FThreadLogger
// Description: N/A
// ----------------------------------------------------------------
class FThreadLogger : public FLog::LCallback
{
public:
	enum
	{
		SUPRESS_INFO	= F_BIT(0),
		SUPRESS_WARNING = F_BIT(1),
		SUPRESS_ERROR	= F_BIT(2),
	};

	FThreadLogger(int Supress);
	~FThreadLogger() { }

	// Clear logs
	void Clear();
	// Returns the enitre log
	const FString& GetLog() const { return m_Log; }
	// Returns only logged warnings
	const FArray<FString>& GetWarnings() const { return m_Warnings; }
	// Returns only logged errors
	const FArray<FString>& GetErrors() const { return m_Errors; }

	virtual bool OnInfo(FThreadID ThreadID, const char*);
	virtual bool OnWarning(FThreadID ThreadID, const char*);
	virtual bool OnError(FThreadID ThreadID, const char*);

private:
	FThreadID m_ThreadID;
	FString m_Log;
	FArray<FString> m_Warnings;
	FArray<FString> m_Errors;
	int m_Supress;
};
