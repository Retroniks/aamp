// ----------------------------------------------------------------
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FString;
class FInputStream;
class FOutputStream;

// ----------------------------------------------------------------
// Class:		FStreamUtil
// Description: N/A
// ----------------------------------------------------------------
class FStreamUtil
{
public:
	static void ReadLine(FInputStream&, FString&);
	static void ReadStream(FInputStream&, FString&);
	static void ReadStreamAsText(FInputStream&, FString&);

	static void WriteLine(FOutputStream&, const FString&);
	static void WriteString(FOutputStream&, const char*);
	static void WriteString(FOutputStream&, const FString&);
	static void WriteNewLine(FOutputStream&);
};
