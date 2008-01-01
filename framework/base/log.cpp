// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "log.h"
#include "libc.h"
#include "vector.h"

namespace
{
	const int BufferSize = 2048;
	char Buffer[BufferSize];

	NFramework::TVector<NFramework::CLog::CLogger*> g_Loggers;
}

// ----------------------------------------------------------------
// Name:		Attach
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Attach(CLog::CLogger *pLogger)
{
	//DECLARE_SCOPE_MUTEX;
	g_Loggers.InsertLast(pLogger);
}

// ----------------------------------------------------------------
// Name:		Detach
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Detach(CLog::CLogger *pLogger)
{
	//DECLARE_SCOPE_MUTEX;
	g_Loggers.EraseElement(pLogger);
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
	//DECLARE_SCOPE_MUTEX;

	StringFormatPtr(Buffer, &pFormat);

	for (int i = 0; i < g_Loggers.GetLength(); i++)
		g_Loggers[i]->Write(Buffer);
}
