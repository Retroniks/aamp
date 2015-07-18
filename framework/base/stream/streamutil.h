// ----------------------------------------------------------------
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/sharedptr.h>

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

// ----------------------------------------------------------------
// Class:		operator >>
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FInputStream& operator >> (FUniquePtr<FInputStream>& s, T& v)
{
	return (*s) >> v;
}

// ----------------------------------------------------------------
// Class:		operator >>
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FInputStream& operator >> (FSharedPtr<FInputStream>& s, T& v)
{
	return (*s) >> v;
}

// ----------------------------------------------------------------
// Class:		operator <<
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FOutputStream& operator << (FUniquePtr<FOutputStream>& s, T& v)
{
	return (*s) << v;
}

// ----------------------------------------------------------------
// Class:		operator <<
// Description: Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FOutputStream& operator << (FSharedPtr<FOutputStream>& s, T& v)
{
	return (*s) << v;
}
