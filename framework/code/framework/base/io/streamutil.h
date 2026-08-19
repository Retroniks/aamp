// ----------------------------------------------------------------
// File: streamutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/sharedptr.h>

class FString;
class FReader;
class FWriter;

// Byte order marks
enum class FByteOrderMark
{
	NONE,
	UTF8,
	UTF16_LE,
	UTF16_BE,
	UTF32_LE,
	UTF32_BE
};

// ----------------------------------------------------------------
// Class:		FStreamUtil
// Description:	N/A
// ----------------------------------------------------------------
class FStreamUtil
{
public:
	// Read a byte order mark if present, leaving the position unchanged when there is none, needs a seekable stream
	static FByteOrderMark ReadBOM(FReader&);
	// Read a line from the stream, returns false when the stream is at its end
	static bool ReadLine(FReader&, FString&);
	// Read the complete stream into a string
	static void ReadStream(FReader&, FString&);
	// Read the complete stream as text into a string
	static void ReadStreamAsText(FReader&, FString&);

	// Write a string followed by a newline
	static void WriteLine(FWriter&, const FString&);
	// Write a null-terminated string
	static void WriteString(FWriter&, const char*);
	// Write a string
	static void WriteString(FWriter&, const FString&);
	// Write a newline
	static void WriteNewLine(FWriter&);
};

// ----------------------------------------------------------------
// Class:		operator >>
// Description:	Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FReader& operator >> (FUniquePtr<FReader>& s, T& v)
{
	return (*s) >> v;
}

// ----------------------------------------------------------------
// Class:		operator >>
// Description:	Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FReader& operator >> (FSharedPtr<FReader>& s, T& v)
{
	return (*s) >> v;
}

// ----------------------------------------------------------------
// Class:		operator <<
// Description:	Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FWriter& operator << (FUniquePtr<FWriter>& s, T& v)
{
	return (*s) << v;
}

// ----------------------------------------------------------------
// Class:		operator <<
// Description:	Serialize with smart pointer to stream
// ----------------------------------------------------------------
template <typename T> FWriter& operator << (FSharedPtr<FWriter>& s, T& v)
{
	return (*s) << v;
}
