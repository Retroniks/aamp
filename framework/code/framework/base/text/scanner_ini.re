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
	re2c:yyfill:enable			= 0;
	re2c:indent:top				= 1;

	"\x00"
	{
		rTokenString = "<EOF>";
		return TOKEN_EOF;
	}
	"//"[^\x00\n]*
	{
		goto next;
	}
	"/*"([^\x00*]|"*"+[^\x00*/])*"*"+"/"
	{
		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		goto next;
	}
	[\n]
	{
		m_LineNumber++;
		goto next;
	}
	[ \t\r\f]
	{
		goto next;
	}
	"["[^\x00\]]+"]"
	{
		rTokenString = FString(pToken + 1, int(m_pCursor - pToken) - 2);
		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		return TOKEN_SECTION;
	}
	[^\x00\n\r\[\]]+
	{
		rTokenString = FString(pToken, int(m_pCursor - pToken));
		return TOKEN_PROPERTY;
	}
	[^]
	{
		LogError(FStringFormat("unexpected character '%c'\n", *pToken));
		goto done;
	}
	*/

done:
	return TOKEN_EOF;
}
