// ----------------------------------------------------------------
// File: stringtools.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <cstdarg>
#include <framework/base/base.h>

class FDuration;
class FString;
class FStringView;

enum
{
	F_STRING_INVALID_POSITION = -1
};

// ----------------------------------------------------------------
// Class:		FStringTools
// Description:	N/A
// ----------------------------------------------------------------
class FStringTools
{
public:
	// Returns true if the parameter is any printable character including space
	static bool IsPrint(char Char);
	// Returns true if the parameter is any printable character not including whitespace
	static bool IsGraph(char Char);
	// Returns true if the parameter is a whitespace space character, including tab
	static bool IsSpace(char Char);
	// Returns true if the parameter is a alphabetic character
	static bool IsAlpha(char Char);
	// Returns true if the parameter is a numeric character
	static bool IsNumeric(char Char);
	// Returns true if the parameter is a alphabetic or numeric character
	static bool IsAlphanumeric(char Char);
	// Returns true if the parameter is an uppercase alphabetic letter
	static bool IsUpper(char Char);
	// Returns true if the parameter is an lowercase alphabetic letter
	static bool IsLower(char Char);
	// Converts parameter c to its uppercase equivalent
	static char ToUpper(char Char);
	// Converts parameter c to its lowercase equivalent
	static char ToLower(char Char);
	// Interpreters the string as an integral value
	static int32 ParseInt32(const char* pStr);
	// Interpreters the string as an 64-bit integral value
	static int64 ParseInt64(const char* pStr);
	// Interpreters the string as an boolean value
	static bool ParseBool(const char* pStr);
	// Interpreters the string as a 32-bit floating point value
	static float32 ParseFloat32(const char* pStr);
	// Parse a finite 32-bit floating point prefix and return the first unconsumed character
	static bool ParseFloat32Prefix(const char* pStr, float32& rValue, const char*& rpEnd);
	// Parse a 32-bit integer prefix and return the first unconsumed character
	static bool ParseInt32Prefix(const char* pStr, int32& rValue, const char*& rpEnd);
	// Interpreters the string as a 64-bit floating point value
	static float64 ParseFloat64(const char* pStr);

	// Skip whitespace and return the first non-whitespace character
	static const char* SkipWhitespace(const char* pStr);

	// Copy c-string from pSrc to pDest
	static void Copy(char* pDest, const char* pSrc, int BufferSize);
	// Concatenate c-string pStc to pDest
	static void Concat(char* pDest, const char* pSrc, int BufferSize);
	// Finds the position of the specified character, returns F_STRING_INVALID_POSITION if not found
	static int Find(const char* pStr, char ToFind);
	// Finds the position of the specified sub-string, returns F_STRING_INVALID_POSITION if not found
	static int Find(const char* pStr, const char* pToFind);
	// Finds the position of the specified character in a string view, returns F_STRING_INVALID_POSITION if not found
	static int Find(const FStringView& String, char ToFind, int iStart = 0);
	// Finds the position of the specified sub-string in a string view, returns F_STRING_INVALID_POSITION if not found
	static int Find(const FStringView& String, const FStringView& ToFind, int iStart = 0);
	// Finds the position of the specified sub-string ignoring casing, returns F_STRING_INVALID_POSITION if not found
	static int FindCaseInsensitive(const FStringView& String, const FStringView& ToFind, int iStart = 0);
	// Finds the position of the specified character starting from the end, returns F_STRING_INVALID_POSITION if not found
	static int FindReverse(const char* pStr, char ToFind);
	// Finds the position of the specified character in a string view starting from the end, returns F_STRING_INVALID_POSITION if not found
	static int FindReverse(const FStringView& String, char ToFind, int iStart = -1);
	// Returns the length of the string
	static int Length(const char* pSrc);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int Compare(const char* pStr0, const char* pStr1);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int Compare(const char* pStr0, const char* pStr1, int Max);
	// Returns an integral value indicating the relationship between two string views where 0 mean equal
	static int Compare(const FStringView& String0, const FStringView& String1);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int CompareCaseInsensitive(const char* pStr0, const char* pStr1);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int CompareCaseInsensitive(const char* pStr0, const char* pStr1, int Max);
	// Returns an integral value indicating the relationship between two string views ignoring casing where 0 mean equal
	static int CompareCaseInsensitive(const FStringView& String0, const FStringView& String1);
	// Reads data from the specified string and stores it according to the parameter format into the locations given by the additional arguments
	static int Parse(const char* pStr, const char* pFormat, ...);
	// Reads data from the specified string and stores it according to the parameter format into the locations given by the additional arguments
	static int ParseArgList(const char* pStr, const char* pFormat, va_list ArgList);

	// Writes into the specified string consisting on a sequence of data formatted as the format argument specifies and returns the number of chars writtern
	static int Format(char* pDest, int BufferSize, const char* pFormat, ...);
	// Writes into the specified string consisting on a sequence of data formatted as the format argument specifies and returns the number of chars writtern
	static int FormatArgList(char* pDest, int BufferSize, const char* pFormat, va_list ArgList);
	// Format a number using a thousands operator, eg 1000000 -> 1 000 000
	static FString FormatThousands(int64 Number, char ThousandsSymbol = ' ');
	// Format byte size into a human readable format
	static FString FormatSizeAutomatic(uint64 Bytes);
	// Format duration into a human readable format
	static FString FormatDurationAutomatic(const FDuration& ElapsedTime);

	// Converts a display string to a PascalCase ASCII alphanumeric name
	static FString GetCanonicalName(const FString& DisplayName);

	// Expands environment-variable strings and replaces them with the values defined for the current user
	static FString ExpandEnvironmentVariables(const FString&);

	// Returns true if the string matches the pattern consisting of *?
	static bool MatchWildcards(const char* pString, const char* pPattern);
	// Returns true if the string matches the pattern consisting of *? ignoring case
	static bool MatchWildcardsCaseInsensitive(const char* pString, const char* pPattern);

	// Decodes one UTF-8 codepoint from pStr into rCodepoint and returns the number of bytes consumed (1-4). On invalid sequences, emits U+FFFD and consumes 1 byte
	static int DecodeUtf8Codepoint(const char* pStr, uint32& rCodepoint);
	// Returns the byte size of the UTF-8 codepoint immediately before BytePos
	static int GetUtf8PrevCodepointSize(const char* pStr, int BytePos);
};
