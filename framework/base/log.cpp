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
void CLog::Attach(CLog::CLogger *_pLogger)
{
	g_Loggers.InsertLast(_pLogger);
}

// ----------------------------------------------------------------
// Name:		Detach
// Description: None
// ----------------------------------------------------------------
void CLog::Detach(CLog::CLogger *_pLogger)
{
	g_Loggers.EraseElement(_pLogger);
}

// ----------------------------------------------------------------
// Name:		SetVerboseThreshold
// Description: None
// ----------------------------------------------------------------
void CLog::SetVerboseThreshold(uint8 _Threshold)
{
	ms_VerboseThreshold = _Threshold;
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void CLog::Write(const char *_pFormat, ...)
{
	int8 Buffer[BufferSize];
	NFoo::StringCFormatArgList(Buffer, &_pFormat);

	NFoo::NLog::Write(Buffer);

	for (int i = 0; i < g_Loggers.Length(); i++)
		g_Loggers[i]->Write(Buffer);
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
void CLog::Write(int _VerboseLevel, const char *_pFormat, ...)
{
	if (_VerboseLevel <= ms_VerboseThreshold)
	{
		int8 Buffer[BufferSize];
		NFoo::StringCFormatArgList(Buffer, &_pFormat);

		NFoo::NLog::Write(Buffer);

		for (int i = 0; i < g_Loggers.Length(); i++)
			g_Loggers[i]->Write(Buffer);
	}
}
