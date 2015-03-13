// ----------------------------------------------------------------
// File: filelogger.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/file.h>

// ----------------------------------------------------------------
// Class:		FFileLogger
// Description: N/A
// ----------------------------------------------------------------
class FFileLogger : public FLog::LCallback
{
public:
	bool Open(const FString& Filename);

	virtual bool OnPrint(const char* pMessage) { WriteToFile(pMessage); return true; }
	virtual bool OnInfo(const char* pMessage) { WriteToFile(pMessage); return true; }
	virtual bool OnWarning(const char* pMessage) { WriteToFile(pMessage); return true; }
	virtual bool OnError(const char* pMessage) { WriteToFile(pMessage); return true; }

private:
	void WriteToFile(const char* pMessage);

	FFileWriter m_File;
};
