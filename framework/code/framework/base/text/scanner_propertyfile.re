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
	":"
	{
		rTokenString = ":";
		return TOKEN_COLON;
	}
	","
	{
		rTokenString = ",";
		return TOKEN_COMMA;
	}
	"{"
	{
		rTokenString = "{";
		return TOKEN_MAP_BEGIN;
	}
	"}"
	{
		rTokenString = "}";
		return TOKEN_MAP_END;
	}
	"["
	{
		rTokenString = "[";
		return TOKEN_ARRAY_BEGIN;
	}
	"]"
	{
		rTokenString = "]";
		return TOKEN_ARRAY_END;
	}
	"join"
	{
		rTokenString = "join";
		return TOKEN_JOIN;
	}
	"file"
	{
		rTokenString = "file";
		return TOKEN_FILE;
	}
	"sequential"
	{
		rTokenString = "sequential";
		return TOKEN_SEQUENTIAL;
	}
	[a-z][a-z0-9]*
	{
		rTokenString = FString(pToken, int(m_pCursor - pToken));

		if (FProperty::GetTypeFromString(rTokenString) != FProperty::T_UNASSIGNED)
			return TOKEN_DATATYPE;

		LogError(FStringFormat("unknown token '%s'\n", rTokenString.GetPtr()));
		return TOKEN_EOF;
	}
	["]([^\x00"\\]|[\\][^\x00])*["]
	{
		// Backslash escapes the next char
		const char* pEnd = m_pCursor - 1;
		for (const char* p = pToken + 1; p < pEnd; p++)
		{
			if (*p == '\\')
				p++;

			rTokenString += *p;
		}

		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		return TOKEN_STRING;
	}
	[']['][^\x00']*['][']
	{
		rTokenString = FString(pToken + 2, int(m_pCursor - pToken) - 4);
		m_LineNumber += CountLineBreaks(pToken, int(m_pCursor - pToken));
		return TOKEN_STRING;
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
