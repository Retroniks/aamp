// ----------------------------------------------------------------
// File: scanner.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>

class FInputStream;

// ----------------------------------------------------------------
// Class:		FScanner
// Description:	re2c scanner base class
// ----------------------------------------------------------------
class FScanner
{
public:
	FScanner(FInputStream&);
	virtual ~FScanner() { }

	// Log error at the current line number
	void LogError(const FString&);

protected:
	static int CountLineBreaks(const char* pString, int nLength);

protected:
	FString m_Source;
	FString m_SourceName;
	char* m_pCursor;
	char* m_pLimit;
	int m_LineNumber;
};
