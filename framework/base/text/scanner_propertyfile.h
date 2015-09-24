// ----------------------------------------------------------------
// File: scanner_propertyfile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/text/scanner.h>

class FInputStream;

// ----------------------------------------------------------------
// Class:		FScanner_PropertyFile
// Description:	N/A
// ----------------------------------------------------------------
class FScanner_PropertyFile : public FScanner
{
public:
	enum LToken
	{
		TOKEN_ARRAY_BEGIN	= F_BIT(0),
		TOKEN_ARRAY_END		= F_BIT(1),
		TOKEN_MAP_BEGIN		= F_BIT(2),
		TOKEN_MAP_END		= F_BIT(3),
		TOKEN_COLON			= F_BIT(4),
		TOKEN_COMMA			= F_BIT(5),
		TOKEN_DATATYPE		= F_BIT(6),
		TOKEN_JOIN			= F_BIT(7),
		TOKEN_FILE			= F_BIT(8),
		TOKEN_SEQUENTIAL	= F_BIT(9),
		TOKEN_STRING		= F_BIT(10),
		TOKEN_EOF			= F_BIT(11),
	};

	// Construct from stream
	FScanner_PropertyFile(FInputStream& rStream) : FScanner(rStream) { }
	// Scan next token
	LToken ScanNext(FString& rTokenString);
};
