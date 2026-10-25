// ----------------------------------------------------------------
// File: textencoding.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FString;

// ----------------------------------------------------------------
// Class:		FTextEncoding
// Description:	Character encodings of a text
// ----------------------------------------------------------------
class FTextEncoding
{
public:
	// Decodes one UTF-8 codepoint from pStr into rCodepoint and returns the number of bytes consumed (1-4). On invalid sequences, emits U+FFFD and consumes 1 byte
	static int DecodeUtf8Codepoint(const char* pStr, uint32& rCodepoint);
	// Returns the byte size of the UTF-8 codepoint immediately before BytePos
	static int GetUtf8PrevCodepointSize(const char* pStr, int BytePos);
	// Converts a string in the DOS code page 437 to UTF-8
	static FString ConvertCp437ToUtf8(const FString& Text);
	// Converts a string in ISO 8859-1 (Latin-1) to UTF-8
	static FString ConvertLatin1ToUtf8(const FString& Text);
};
