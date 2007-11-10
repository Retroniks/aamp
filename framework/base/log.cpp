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
	const int BufferSize = 1024;

	NFramework::TVector<NFramework::CLog::CLogger*> g_Loggers;
}

uint8 NFramework::CLog::ms_VerboseThreshold = 0xFF;

// ----------------------------------------------------------------
// Name:		Attach
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Attach(CLog::CLogger *pLogger)
{
	g_Loggers.InsertLast(pLogger);
}

// ----------------------------------------------------------------
// Name:		Detach
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Detach(CLog::CLogger *pLogger)
{
	g_Loggers.EraseElement(pLogger);
}

// ----------------------------------------------------------------
// Name:		SetVerboseThreshold
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::SetVerboseThreshold(uint8 Threshold)
{
	ms_VerboseThreshold = Threshold;
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Write(const char *pFormat, ...)
{
	char Buffer[BufferSize];

	NFramework::StringFormatArgList(Buffer, &pFormat);

	for (int i = 0; i < g_Loggers.GetLength(); i++)
		g_Loggers[i]->Write(Buffer);
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void NFramework::CLog::Write(int VerboseLevel, const char *pFormat, ...)
{
	if (VerboseLevel <= ms_VerboseThreshold)
	{
		char Buffer[BufferSize];

		NFramework::StringFormatArgList(Buffer, &pFormat);

		for (int i = 0; i < g_Loggers.GetLength(); i++)
			g_Loggers[i]->Write(Buffer);
	}
}
