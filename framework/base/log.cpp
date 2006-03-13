// ----------------------------------------------------------------
// File: log.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/log.h>
#include <foo/base/string.h>
#include <framework/base/log.h>
#include <framework/func/vector.h>

using namespace NFramework;;

namespace
{
	const int BufferSize = 1024;

	TVector<CLog::CLogger*> g_Loggers;
}

uint8 CLog::ms_VerboseThreshold = 0xFF;

// ----------------------------------------------------------------
// Name:		Attach
// Description: None
// ----------------------------------------------------------------
void CLog::Attach(CLog::CLogger *pLogger)
{
	g_Loggers.InsertLast(pLogger);
}

// ----------------------------------------------------------------
// Name:		Detach
// Description: None
// ----------------------------------------------------------------
void CLog::Detach(CLog::CLogger *pLogger)
{
	g_Loggers.EraseElement(pLogger);
}

// ----------------------------------------------------------------
// Name:		SetVerboseThreshold
// Description: None
// ----------------------------------------------------------------
void CLog::SetVerboseThreshold(uint8 Threshold)
{
	ms_VerboseThreshold = Threshold;
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void CLog::Write(const char *pFormat, ...)
{
	int8 Buffer[BufferSize];
	NFoo::StringCFormatArgList(Buffer, &pFormat);

	NFoo::NLog::Write(Buffer);

	for (int i = 0; i < g_Loggers.GetLength(); i++)
		g_Loggers[i]->Write(Buffer);
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void CLog::Write(int VerboseLevel, const char *pFormat, ...)
{
	if (VerboseLevel <= ms_VerboseThreshold)
	{
		int8 Buffer[BufferSize];
		NFoo::StringCFormatArgList(Buffer, &pFormat);

		NFoo::NLog::Write(Buffer);

		for (int i = 0; i < g_Loggers.GetLength(); i++)
			g_Loggers[i]->Write(Buffer);
	}
}
