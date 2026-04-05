// ----------------------------------------------------------------
// File: scanner_ini.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/property.h>
#include "scanner_ini.h"

// ----------------------------------------------------------------
// Function:	ScanNext
// Description:	N/A
// ----------------------------------------------------------------
FScanner_INI::LToken FScanner_INI::ScanNext(FString& rTokenString)
{
	rTokenString.Clear();

next:
	char* pToken = m_pCursor;
	char* pMarker = m_pCursor;

	/*!re2c
	re2c:define:YYCTYPE			= "char";
	re2c:define:YYMARKER		= pMarker;
	re2c:define:YYCURSOR		= m_pCursor;
	re2c:define:YYLIMIT			= m_pLimit;
	re2c:define:YYFILL			= "{ F_ASSERT(m_pCursor <= m_pLimit); if (m_pCursor == m_pLimit) { rTokenString = \"<EOF>\"; return TOKEN_EOF; } }";
	re2c:define:YYFILL:naked	= 1;
	re2c:indent:top				= 1;

	"//".*						{ goto next; }
	"/*"[^*/]*"*/"				{ m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken)); goto next; }
	[\n]						{ m_LineNumber++; goto next; }
	[ \t\r\f]					{ goto next; }
	"["[^\]]+"]"				{
		rTokenString = FString(pToken + 1, int(m_pCursor - pToken) - 2);
		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		return TOKEN_SECTION;
	}
	[^\n\r\[\]]+				{
		rTokenString = FString(pToken, int(m_pCursor - pToken));
		return TOKEN_PROPERTY;
	}
	[^]							{
		LogError(FStringFormat("unexpected character '%c'\n", *pToken));
		return TOKEN_EOF;
	}
	*/

	return TOKEN_EOF;
}
