// ----------------------------------------------------------------
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/sharedptr.h>

class FString;
class FReader;
class FWriter;

// ----------------------------------------------------------------
// Class:		FStreamUtil
// Description: N/A
// ----------------------------------------------------------------
class FStreamUtil
{
public:
	static void ReadLine(FReader&, FString&);
	static void ReadStream(FReader&, FString&);
	static void ReadStreamAsText(FReader&, FString&);

	static void WriteLine(FWriter&, const FString&);
	static void WriteString(FWriter&, const char*);
	static void WriteString(FWriter&, const FString&);
	static void WriteNewLine(FWriter&);
};

// ----------------------------------------------------------------
// Class:		operator >>
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FReader& operator >> (FUniquePtr<FReader>& s, T& v)
{
	return (*s) >> v;
}

// ----------------------------------------------------------------
// Class:		operator >>
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FReader& operator >> (FSharedPtr<FReader>& s, T& v)
{
	return (*s) >> v;
}

// ----------------------------------------------------------------
// Class:		operator <<
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FWriter& operator << (FUniquePtr<FWriter>& s, T& v)
{
	return (*s) << v;
}

// ----------------------------------------------------------------
// Class:		operator <<
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FWriter& operator << (FSharedPtr<FWriter>& s, T& v)
{
	return (*s) << v;
}
