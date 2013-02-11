// ----------------------------------------------------------------
// File: base.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "base.h"
#include "libc.h"
#include "tracelog.h"
#include "sys/sys.h"

// ----------------------------------------------------------------
// Function:	FTraceMessage
// Description: N/A
// ----------------------------------------------------------------
void FTraceMessage(const char* pFormat, ...)
{
	const int BufferSize = 4096;
	static char pBuffer[BufferSize];

	va_list ArgList;
	va_start(ArgList, pFormat);
	FStringTools::FormatArgList(pBuffer, BufferSize, pFormat, ArgList);
	va_end(ArgList);

	FSystem::Trace(pBuffer);
	FTraceLog::OnTrace(pBuffer);
}
