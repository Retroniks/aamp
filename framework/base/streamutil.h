// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STREAMUTIL
#define FRAMEWORK_STREAMUTIL

#include <framework/base/base.h>

class FString;
class FInputStream;
class FOutputStream;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CStreamUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CStreamUtil
{
public:
	static void ReadLine(FInputStream &, FString &);
	static void ReadStream(FInputStream &, FString &);
	static void ReadStreamAsText(FInputStream &, FString &);

	static void WriteLine(FOutputStream &, const FString &);
	static void WriteString(FOutputStream &, const char *);
	static void WriteString(FOutputStream &, const FString &);
	static void WriteNewLine(FOutputStream &);

	static void WriteStringBinary(FOutputStream &, const char *);
	static void WriteStringBinary(FOutputStream &, const FString &);
	static void ReadStringBinary(FInputStream &, FString &);
};

#endif
