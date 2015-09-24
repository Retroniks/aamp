// ----------------------------------------------------------------
// File: scanner_ini.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/text/scanner.h>

class FInputStream;

// ----------------------------------------------------------------
// Class:		FScanner_INI
// Description:	N/A
// ----------------------------------------------------------------
class FScanner_INI : public FScanner
{
public:
	enum LToken
	{
		TOKEN_SECTION		= F_BIT(0),
		TOKEN_PROPERTY		= F_BIT(1),
		TOKEN_EOF			= F_BIT(2),
	};

	// Construct from stream
	FScanner_INI(FInputStream& rStream) : FScanner(rStream) { }
	// Scan next token
	LToken ScanNext(FString& rTokenString);
};
