// ----------------------------------------------------------------
// File: string.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <stdarg.h> // meh
#include <framework/base/base.h>
#include <framework/base/types/concepts.h>
#include "array.h"

class FTime;
class FString;
class FReader;
class FWriter;
class FStaticString;

enum
{
	F_STRING_INVALID_POSITION = -1
};

// ----------------------------------------------------------------
// Class:		FStringTools
// Description: N/A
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
	// Interpreters the string as an floating point value
	static fp32 ParseFloat(const char* pStr);

	// Copy c-string from pSrc to pDest
	static void Copy(char* pDest, const char* pSrc, int BufferSize);
	// Concatenate c-string pStc to pDest
	static void Concat(char* pDest, const char* pSrc, int BufferSize);
	// Finds the position of the specified character, returns F_STRING_INVALID_POSITION if not found
	static int Find(const char* pStr, char ToFind);
	// Finds the position of the specified sub-string, returns F_STRING_INVALID_POSITION if not found
	static int Find(const char* pStr, const char* pToFind);
	// Finds the position of the specified character starting from the end, returns F_STRING_INVALID_POSITION if not found
	static int FindReverse(const char* pStr, char ToFind);
	// Returns the length of the string
	static int Length(const char* pSrc);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int Compare(const char* pStr0, const char* pStr1);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int Compare(const char* pStr0, const char* pStr1, int Max);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int CompareCaseInsensitive(const char* pStr0, const char* pStr1);
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	static int CompareCaseInsensitive(const char* pStr0, const char* pStr1, int Max);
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
	// Format elapsed time into a human readable format
	static FString FormatTimeAutomatic(const FTime& ElapsedTime);

	// Expands environment-variable strings and replaces them with the values defined for the current user
	static FString ExpandEnvironmentVariables(const FString&);

	// Returns true if the string matches the pattern consisting of *?
	static bool MatchWildcards(const char* pString, const char* pPattern);
};

// ----------------------------------------------------------------
// Class:		FString
// Description: String class
// ----------------------------------------------------------------
class FString
{
	typedef FArrayInplace<char, 128 - sizeof(FArray<char, true>), true> LArray;

public:
	// Constructs an empty string
	FString();
	// Constructs a string from a null terminated char array
	FString(const char* pString);
	// Constructs a string from a char array with a specified length
	FString(const char* pString, int Length);
	// Constructs a copy of another string
	FString(const FString&);
	// Constructs a copy of another string
	FString(const FStaticString&);
	// Constructs from rvalue reference
	FString(FString&& rString) noexcept : m_Array(FMove(rString.m_Array)) {}
	// Destruct string
	~FString();

	// Remove leading and trailing whitespaces
	void Trim();
	// Remove trailing whitespaces
	void TrimTrailing();
	// Set zero-length string
	void Clear();
	// Tries to reduce the capacity to avoid wasting storage
	void OptimizeCapacity();
	// Inserts a char at the specified index
	void InsertAt(int Index, char Char);
	// Inserts a string at the specified index
	void InsertAt(int Index, const FString& Text);
	// Removes the char at the specified index
	void RemoveAt(int Index);
	// Removes the chars in the range [iStart, iEnd)
	void RemoveRange(int iStart, int iEnd);
	// Removes the last char
	void PopBack(int nCount = 1);
	// Format string using printf syntax
	const FString& Format(const char* pFormat, ...);
	// Parse string using scanf syntax
	void Parse(const char* pFormat, ...) const;

	// Find the specified substring, returns F_STRING_INVALID_POSITION if not found
	int Find(const FString& String, int iStart = 0) const;
	// Find the specified substring ignoring casing, returns F_STRING_INVALID_POSITION if not found
	int FindCaseInsensitive(const FString& String, int iStart = 0) const;
	// Find the specified char, returns F_STRING_INVALID_POSITION if not found
	int Find(char Char, int iStart = 0) const;
	// Find the specified char beginning from the end, returns F_STRING_INVALID_POSITION if not found. Start -1 means starting from the end
	int FindReverse(char Char, int iStart = -1) const;
	// Replace the specified character with a new one
	bool Replace(char Replace, char With);
	// Replace the specified substring with a new one
	bool Replace(const FString& Replace, const FString& With);
	// Split string into multiple substrings separated by a char
	void Split(FArray<FString>& rSubstrings, char Seperator = ' ') const;
	// Removes all occurrences of a specified char
	void RemoveAll(char Char);
	// Convert string to lowercase
	void MakeLowerCase();
	// Convert string to uppercase
	void MakeUpperCase();

	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Length);
	// Set string length
	void SetLength(int Length);

	// Interpreters the string as an 32-bit integral value
	int32 ParseInt32() const;
	// Interpreters the string as an 64-bit integral value
	int64 ParseInt64() const;
	// Interpreters the string as an boolean value
	bool ParseBool() const;
	// Interpreters the string as an floating point value
	fp32 ParseFloat() const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TENUM> TENUM ParseEnum(const char** ppTbl, int Base = 0);
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <FConcept::Unsigned TVALUE> bool ParseFlags(TVALUE& rValue, const char** ppTbl, int BaseBit = 0);

	// Returns a lowercase copy of the string
	FString GetLowerCase() const;
	// Returns a uppercase copy of the string
	FString GetUpperCase() const;
	// Returns the substring [iStart, iEnd)
	FString GetSubstring(int iStart, int iEnd = -1) const;
	// Returns the substring from beginning to the separator and advances the start position
	bool GetSubstringBySeparator(int& iStart, char Separator, FString& rSubstring) const;

	// Returns true if this string begins with the specified substring
	bool BeginsWith(const FString& Substring, bool bCaseSensitive) const;
	// Returns true if this string ends with the specified substring
	bool EndsWith(const FString& Substring, bool bCaseSensitive) const;
	// Returns true if the string is empty otherwise false
	bool IsEmpty() const;
	// Returns false if the string is empty otherwise true
	bool IsNonEmpty() const;
	// Return true if the specified index is valid
	bool IsValidIndex(int Index) const;

	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	int Compare(const FString& Other) const;
	// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
	int CompareCaseInsensitive(const FString& Other) const;

	// Copies the content of another string
	void operator = (const FString& Other) { m_Array = Other.m_Array; }
	// Moves the content from another string
	void operator = (FString&& rOther) noexcept { m_Array = FMove(rOther.m_Array); }
	// Returns true if the two strings are equal, otherwise false
	bool operator == (const char*) const;
	// Returns true if the two strings are equal, otherwise false
	bool operator == (const FString&) const;
	// Returns true if the two strings are non-equal, otherwise false
	bool operator != (const FString&) const;
	// Returns true if the first character that does not match has a lesser value than the argument
	bool operator < (const FString&) const;
	// Returns true if the first character that does not match has a greater value than the argument
	bool operator > (const FString&) const;
	// Appends a character
	void operator += (char);
	// String concatenation
	void operator += (const FString&);
	// Appends a character
	FString operator + (char) const;
	// String concatenation
	FString operator + (const FString&) const;
	// String concatenation
	friend FString operator + (const char* pString1, const FString& String2) { return FString(pString1) + String2; }

	// Accesses an individual character
	F_INLINE char operator [] (int i) const { return m_Array[i]; }
	// Accesses an individual character
	F_INLINE char& operator [] (int i) { return m_Array[i]; }

	// Returns the number of characters in this string
	F_INLINE int GetLength() const { return m_Array.GetNum() - 1; }
	// Returns the first character in the string
	F_INLINE char& GetFirst() { return m_Array.GetFirst(); }
	// Returns the last character in the string
	F_INLINE char& GetLast() { return m_Array[GetLength()-1]; }
	// Returns the first character in the string
	F_INLINE const char& GetFirst() const { return m_Array.GetFirst(); }
	// Returns the last character in the string
	F_INLINE const char& GetLast() const { return m_Array[GetLength() - 1]; }
	// Returns the pointer to the content of the string
	F_INLINE const char* GetPtr() const { return m_Array.GetPtr(); }
	// Returns the pointer to the content of the string
	F_INLINE char* GetPtr() { return m_Array.GetPtr(); }

	// Deserialize
	friend FReader& operator >> (FReader&, FString&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FString&);

	// Compatibility with range-based for loops in C++11
	char* begin() { return GetPtr(); }
	char* end() { return GetPtr() + GetLength(); }
	const char* begin() const { return GetPtr(); }
	const char* end() const { return GetPtr() + GetLength(); }

protected:
	LArray m_Array;
};
F_ASSERT_STATIC(sizeof(FString) == 128);

// ----------------------------------------------------------------
// Function:	ParseEnum
// Description: N/A
// ----------------------------------------------------------------
template <typename TENUM>
TENUM FString::ParseEnum(const char** ppTbl, int Base)
{
	int Value = Base;
	FString StrLower = GetLowerCase();

	while (*ppTbl)
	{
		if (StrLower == *ppTbl)
			return (TENUM)Value;

		++ppTbl;
		++Value;
	}

	F_ASSERT_MSG(false, "Invalid enum value");
	return TENUM();
}

// ----------------------------------------------------------------
// Function:	ParseFlags
// Description: N/A
// ----------------------------------------------------------------
template <FConcept::Unsigned TVALUE>
bool FString::ParseFlags(TVALUE& rValue, const char** ppTbl, int BaseBit)
{
	FString FlagStr;
	FString StrLower = GetLowerCase();

	for (int iChar = 0; iChar < StrLower.GetLength();)
	{
		// Get flag sign
		char Op = StrLower[iChar++];
		if (Op != '-' && Op != '+')
		{
			F_ASSERT(false);
			return false;
		}

		// Get flag string
		FlagStr.Clear();
		while (iChar < StrLower.GetLength() && StrLower[iChar] != '-' && StrLower[iChar] != '+')
		{
			char Char = StrLower[iChar++];
			F_ASSERT_MSG(Char == FStringTools::ToLower(Char), "All flags should be in lower case");
			FlagStr += Char;
		}

		// Find flag string in lookup table
		if (FlagStr == "all")
		{
			if (Op == '+')
				rValue = TVALUE(~0);
			else
				rValue = TVALUE(0);
		}
		else
		{
			bool bFlagFound = false;
			for (int iTbl = 0; ppTbl[iTbl] != nullptr; iTbl++)
			{
				int BitValue = 1 << (BaseBit + iTbl);

				if (FlagStr == ppTbl[iTbl])
				{
					if (Op == '+')
						rValue |= BitValue;
					else
						rValue &= ~BitValue;

					bFlagFound = true;
					break;
				}
			}

			if (!bFlagFound)
				FLog::Warning("FPropertyMap: '%s' is not a valid flag", FlagStr.GetPtr());
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Class:		FStringLower
// Description: String that always constructs in lower case
// ----------------------------------------------------------------
class FStringLower : public FString
{
public:
	// Creates a zero-length string
	FStringLower() { }
	// Creates a string from a null terminated char array
	FStringLower(const char* pString) : FString(pString) { this->MakeLowerCase(); }
	// Creates a copy of another string
	FStringLower(const FString& String) : FString(String) { this->MakeLowerCase(); }
	// Creates a copy of another string
	FStringLower(const FStaticString& String) : FString(String) { this->MakeLowerCase(); }
};

// ----------------------------------------------------------------
// Class:		FStringUpper
// Description: String that always constructs in upper case
// ----------------------------------------------------------------
class FStringUpper : public FString
{
public:
	// Creates a zero-length string
	FStringUpper() { }
	// Creates a string from a null terminated char array
	FStringUpper(const char* pString) : FString(pString) { this->MakeUpperCase(); }
	// Creates a copy of another string
	FStringUpper(const FString& String) : FString(String) { this->MakeUpperCase(); }
	// Creates a copy of another string
	FStringUpper(const FStaticString& String) : FString(String) { this->MakeUpperCase(); }
};

// Easy printf style string construction
#define FStringFormat FString().Format

extern const FString F_STRING_EMPTY;