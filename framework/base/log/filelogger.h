// ----------------------------------------------------------------
// File: filelogger.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/string.h>
#include <framework/base/io/file.h>

// ----------------------------------------------------------------
// Class:		FFileLogger
// Description: N/A
// ----------------------------------------------------------------
class FFileLogger : public FLog::LCallback
{
public:
	bool Open(const FString& Filename);

	virtual bool OnPrint(FThreadID, const char* pMessage) { WriteToFile(pMessage); return true; }
	virtual bool OnInfo(FThreadID, const char* pMessage) { WriteToFile(pMessage); return true; }
	virtual bool OnWarning(FThreadID, const char* pMessage) { WriteToFile(pMessage); return true; }
	virtual bool OnError(FThreadID, const char* pMessage) { WriteToFile(pMessage); return true; }

private:
	void WriteToFile(const char* pMessage);

	FFileWriter m_File;
};
