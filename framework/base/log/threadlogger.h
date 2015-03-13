// ----------------------------------------------------------------
// File: threadlogger.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/containers/string.h>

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
    // Return the enitre log
	const FString& GetLog() const { return m_Log; }
	// Return logged warnings
	const FArray<FString>& GetWarnings() const { return m_Warnings; }
	// Return logged errors
	const FArray<FString>& GetErrors() const { return m_Errors; }
	// Return number of logged warnings
	int GetNumWarnings() const { return m_Warnings.GetLength(); }
	// Return number of logged errors
	int GetNumErrors() const { return m_Errors.GetLength(); }

	virtual bool OnInfo(const char*);
	virtual bool OnWarning(const char*);
	virtual bool OnError(const char*);

private:
	FThreadID m_ThreadID;
	FString m_Log;
	FArray<FString> m_Warnings;
	FArray<FString> m_Errors;
	int m_Supress;
};
