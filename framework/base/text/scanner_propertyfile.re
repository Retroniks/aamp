// ----------------------------------------------------------------
// File: scanner_propertyfile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/property.h>
#include "scanner_propertyfile.h"

// ----------------------------------------------------------------
// Function:	ScanNext
// Description:	N/A
// ----------------------------------------------------------------
FScanner_PropertyFile::LToken FScanner_PropertyFile::ScanNext(FString& rTokenString)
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
	":"							{ rTokenString = ":"; return TOKEN_COLON; }
	","							{ rTokenString = ","; return TOKEN_COMMA; }
	"{"							{ rTokenString = "{"; return TOKEN_MAP_BEGIN; }
	"}"							{ rTokenString = "}"; return TOKEN_MAP_END; }
	"["							{ rTokenString = "["; return TOKEN_ARRAY_BEGIN; }
	"]"							{ rTokenString = "]"; return TOKEN_ARRAY_END; }
	"join"						{ rTokenString = "join"; return TOKEN_JOIN; }
	"file"						{ rTokenString = "file"; return TOKEN_FILE; }
	"sequential"				{ rTokenString = "sequential"; return TOKEN_SEQUENTIAL; }
	[a-z][a-z0-9]*				{
		rTokenString = FString(pToken, int(m_pCursor - pToken));

		if (FProperty::GetTypeFromString(rTokenString) != FProperty::T_UNASSIGNED)
			return TOKEN_DATATYPE;

		LogError(FStringFormat("unknown token '%s'\n", rTokenString.GetPtr()));
		return TOKEN_EOF;
	}
	["][^"]*["]					{
		rTokenString = FString(pToken + 1, int(m_pCursor - pToken) - 2);
		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		return TOKEN_STRING;
	}
	[']['][^']*['][']			{
		rTokenString = FString(pToken + 2, int(m_pCursor - pToken) - 4);
		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		return TOKEN_STRING;
	}
	[^]							{
		LogError(FStringFormat("unexpected character '%c'\n", *pToken));
		return TOKEN_EOF;
	}
	*/

	return TOKEN_EOF;
}
