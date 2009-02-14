// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "system.h"
#include "string.h"
#include "libc.h"
#include "log.h"

using namespace NFramework;

namespace
{
	const int BufferSize = 4 * 1024;
	char Buffer[BufferSize];

	NFramework::CMutex g_LogMutex;
	NFramework::TArray< TSharedPtr<CLog::ILogger> > g_Loggers;
}

// ----------------------------------------------------------------
// Name:		Attach
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Attach(const TSharedPtr<ILogger> &Logger)
{
	FW_SCOPEMUTEX(g_LogMutex);
	g_Loggers.PushBack(Logger);
}

// ----------------------------------------------------------------
// Name:		Detach
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Detach(const TSharedPtr<ILogger> &Logger)
{
	FW_SCOPEMUTEX(g_LogMutex);
	g_Loggers.Remove(Logger);
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Write(const CString &String)
{
	Write("%s\n", String.GetPointer());
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Write(const char *pFormat, ...)
{
	FW_SCOPEMUTEX(g_LogMutex);

	StringFormatPtr(Buffer, BufferSize, &pFormat);

	DebugOutput(Buffer);

	for (int i = 0; i < g_Loggers.GetSize(); i++)
		g_Loggers[i]->Write(Buffer);
}
