// ----------------------------------------------------------------
// File: scanner.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/stream/stream.h>
#include "scanner.h"

// ----------------------------------------------------------------
// Function:	FScanner
// Description: N/A
// ----------------------------------------------------------------
FScanner::FScanner(FInputStream& rStream)
{
	const fint Size = rStream.GetSize();
	m_Source.SetLength(int(Size));
	m_SourceName = rStream.GetDebugName();

	F_VERIFY(rStream.Read(m_Source.GetPtr(), Size) == Size);

	m_pCursor = m_Source.GetPtr();
	m_pLimit = m_Source.GetPtr() + m_Source.GetLength();
	m_LineNumber = 1;
}

// ----------------------------------------------------------------
// Function:	LogError
// Description: N/A
// ----------------------------------------------------------------
void FScanner::LogError(const FString& Message)
{
	FLog::FatalError("%s(%i) : error : %s", m_SourceName.GetPtr(), m_LineNumber, Message.GetPtr());
}

// ----------------------------------------------------------------
// Function:	CountLineBreaks
// Description: N/A
// ----------------------------------------------------------------
int FScanner::CountLineBreaks(const char* pString, int nLength)
{
	int nLineBreaks = 0;
	for (int i = 0; i < nLength; i++)
	{
		if (pString[i] == '\n')
			++nLineBreaks;
	}
	return nLineBreaks;
}
