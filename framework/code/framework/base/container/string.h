// ----------------------------------------------------------------
// File: string.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/types/concepts.h>
#include "array.h"
#include "stringtools.h"

class FReader;
class FWriter;
class FStaticString;

// ----------------------------------------------------------------
// Class:		FString
// Description:	String class
// ----------------------------------------------------------------
class FString
{
	using LArray = FArrayInplace<char, 128 - sizeof(FArray<char, true>), true>;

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
	// Interpreters the string as a 32-bit floating point value
	float32 ParseFloat32() const;
	// Interpreters the string as a 64-bit floating point value
	float64 ParseFloat64() const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TENUM> TENUM ParseEnum(const char* const* ppTbl, int Base = 0);
	// Translate a named enum like ParseEnum, returns false and leaves the value as it is if the table has no such name
	template <typename TENUM> bool TryParseEnum(TENUM& rValue, const char* const* ppTbl, int Base = 0) const;
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <FConcept::Unsigned TVALUE> bool ParseFlags(TVALUE& rValue, const char* const* ppTbl, int BaseBit = 0);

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
	F_INLINE constexpr char operator [] (int i) const { return m_Array[i]; }
	// Accesses an individual character
	F_INLINE constexpr char& operator [] (int i) { return m_Array[i]; }

	// Returns the number of characters in this string
	constexpr int GetLength() const { return m_Array.GetNum() - 1; }
	// Returns the first character in the string
	F_INLINE constexpr char& GetFirst() { return m_Array.GetFirst(); }
	// Returns the last character in the string
	F_INLINE constexpr char& GetLast() { return m_Array[GetLength()-1]; }
	// Returns the first character in the string
	F_INLINE constexpr const char& GetFirst() const { return m_Array.GetFirst(); }
	// Returns the last character in the string
	F_INLINE constexpr const char& GetLast() const { return m_Array[GetLength() - 1]; }
	// Returns the pointer to the content of the string
	constexpr const char* GetPtr() const { return m_Array.GetPtr(); }
	// Returns the pointer to the content of the string
	F_INLINE constexpr char* GetPtr() { return m_Array.GetPtr(); }

	// Deserialize
	friend FReader& operator >> (FReader&, FString&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FString&);

	// Compatibility with range-based for loops in C++11
	constexpr char* begin() { return GetPtr(); }
	constexpr char* end() { return GetPtr() + GetLength(); }
	constexpr const char* begin() const { return GetPtr(); }
	constexpr const char* end() const { return GetPtr() + GetLength(); }

protected:
	LArray m_Array;
};
F_ASSERT_STATIC(sizeof(FString) == 128);

// ----------------------------------------------------------------
// Function:	ParseEnum
// Description:	N/A
// ----------------------------------------------------------------
template <typename TENUM>
TENUM FString::ParseEnum(const char* const* ppTbl, int Base)
{
	TENUM Value = TENUM();
	F_VERIFY_MSG(TryParseEnum(Value, ppTbl, Base), "Invalid enum value");

	return Value;
}

// ----------------------------------------------------------------
// Function:	TryParseEnum
// Description:	N/A
// ----------------------------------------------------------------
template <typename TENUM>
bool FString::TryParseEnum(TENUM& rValue, const char* const* ppTbl, int Base) const
{
	int Value = Base;
	const FString StrLower = GetLowerCase();

	while (*ppTbl)
	{
		if (StrLower == *ppTbl)
		{
			rValue = TENUM(Value);
			return true;
		}

		++ppTbl;
		++Value;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	ParseFlags
// Description:	N/A
// ----------------------------------------------------------------
template <FConcept::Unsigned TVALUE>
bool FString::ParseFlags(TVALUE& rValue, const char* const* ppTbl, int BaseBit)
{
	FString FlagStr;
	const FString StrLower = GetLowerCase();

	for (int iChar = 0; iChar < StrLower.GetLength();)
	{
		// Get flag sign
		const char Op = StrLower[iChar++];
		if (Op != '-' && Op != '+')
		{
			F_ASSERT(false);
			return false;
		}

		// Get flag string
		FlagStr.Clear();
		while (iChar < StrLower.GetLength() && StrLower[iChar] != '-' && StrLower[iChar] != '+')
		{
			const char Char = StrLower[iChar++];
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
				const int BitValue = 1 << (BaseBit + iTbl);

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
// Description:	String that always constructs in lower case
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
// Description:	String that always constructs in upper case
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
