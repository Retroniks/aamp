// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: string.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "array.h"

class FInputStream;
class FOutputStream;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStaticString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStaticString
{
public:
	FStaticString();
	FStaticString(const char* pString);
	FStaticString(const FStaticString& String);

	void operator = (const char* pString);
	void operator = (const FStaticString& String);
	bool operator == (const FStaticString&) const;
	bool operator != (const FStaticString&) const;
	char operator [] (int) const;

	// Returns the number of characters in this string
	int GetLength() const;
	// Interpreters the string as an integral value
	int GetInt() const;
	// Interpreters the string as an boolean value
	bool GetBool() const;
	// Interpreters the string as an floating point value
	fp32 GetFloat() const;
	// Returns the pointer to the content of the string
	const char* GetPtr() const { return m_pString; }

private:
	const char*	m_pString;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FString
// Description: String class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FString
{
public:
	// Creates a zero-length string
	FString();
	// Creates a string from a null terminated char array
	FString(const char* pString);
	// Creates a copy of another string
	FString(const FString& String);
	// Creates a copy of another string
	FString(const FStaticString& String);
	// Destruct string
	~FString();

	// Remove heading and trailing spaces/tabs
	void Trim();
	// Set zero-length string
	void Clear();
	// Inserts a char at the specified index
	void InsertAt(int Index, int Char);
	// Inserts a string at the specified index
	void InsertAt(int Index, const FString& Text);
	// Removes the char at the specified index
	void RemoveAt(int Index);
	// Removes the last char
	void PopBack();
	// Format string using printf syntax
	const FString& Format(const char* pFormat, ...);
	// Parse string using scanf syntax
	void Parse(const char* pFormat, ...) const;

	// Find the specified char, returns -1 if not found
	int Find(char Char, int Start = 0) const;
	// Find the specified substring, returns -1 if not found
	int Find(const FString& String, int Start = 0) const;
	// Find the specified char beginning from the end, returns -1 if not found
	int FindReverse(char Char, int Start = -1) const;
	// Replace the specified substring with a new one
	bool Replace(const FString& Replace, const FString& With);
	// Split string into multiple substrings separated by a char
	void Split(FArray<FString>& rSubStrings, char Seperator = ' ') const;
	// Removes all occurrences of a specified char
	void RemoveAll(char Char);
	// Convert string to lowercase
	void ToLowerCase();
	// Convert string to uppercase
	void ToUpperCase();

	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Size);
	// Set string length
	void SetLength(int Size);

	// Interpreters the string as an integral value
	int ParseInt() const;
	// Interpreters the string as an boolean value
	bool ParseBool() const;
	// Interpreters the string as an floating point value
	fp32 ParseFloat() const;
	// Translate a named enum to an integral value representing that enum starting at Base and increasing
	template <typename TENUM> TENUM ParseEnum(const char** ppTbl, TENUM Default, int Base = 0);
	// Translate a string of format "+flag0+flag1-flag2" into an integral value using the supplied table for mapping a flag name to a bit value
	template <typename TVALUE> bool ParseFlags(TVALUE& rValue, const char** ppTbl, int BaseBit = 0);

	// Returns a lowercase copy of the string
	FString GetLowerCase() const;
	// Returns a uppercase copy of the string
	FString GetUpperCase() const;
	// Returns the substring [iStart, iEnd)
	FString GetSubString(int iStart, int iEnd = -1) const;
	// Returns the substring from beginning to the separator and advances the start position
	bool GetSubStringBySeparator(char Separator, int& iStart, FString& rSubString) const;

	// Returns true if this string begins with the specified substring
	bool BeginsWith(const FString& Substring) const;
	// Returns true if this string ends with the specified substring
	bool EndsWith(const FString& Substring) const;
	// Returns true if the string is empty otherwise false
	bool IsEmpty() const;
	// Returns false if the string is empty otherwise true
	bool IsNotEmpty() const;
	// Return true if the specified index is valid
	bool IsValidIndex(int Index) const;

	// Copies the content of another string to this string
	void operator = (const FString&);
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
	F_FORCEINLINE char operator [] (int i) const { return m_Array[i]; }
	// Accesses an individual character
	F_FORCEINLINE char& operator [] (int i) { return m_Array[i]; }

	// Returns the number of characters in this string
	F_FORCEINLINE int GetLength() const { return m_Array.GetLength()-1; }
	// Returns the first character in the string
	F_FORCEINLINE char& GetFirst() { return m_Array.GetFirst(); }
	// Returns the last character in the string
	F_FORCEINLINE char& GetLast() { return m_Array[GetLength()-1]; }
	// Returns the first character in the string
	F_FORCEINLINE const char& GetFirst() const { return m_Array.GetFirst(); }
	// Returns the last character in the string
	F_FORCEINLINE const char& GetLast() const { return m_Array[GetLength()-1]; }
	// Returns the pointer to the content of the string
	F_FORCEINLINE const char* GetPtr() const { return m_Array.GetPtr(); }
	// Returns the pointer to the content of the string
	F_FORCEINLINE char* GetPtr() { return m_Array.GetPtr(); }

	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FString& o);
	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FString& o);

protected:
	FArrayInplacePOD<char, 64 - sizeof(FArray<char, true>)> m_Array;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseEnum
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TENUM>
TENUM FString::ParseEnum(const char** ppTbl, TENUM Default, int Base)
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

	return Default;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseFlags
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TVALUE>
bool FString::ParseFlags(TVALUE& rValue, const char** ppTbl, int BaseBit)
{
	FString FlagStr;
	FString StrLower = GetLowerCase();

	for (int iChar = 0; iChar < StrLower.GetLength();)
	{
		// Get flag sign
		char Op = StrLower[iChar++];
		if (Op != '-' && Op != '+')
			return false;

		// Get flag string
		FlagStr.Clear();
		while (iChar < StrLower.GetLength() && StrLower[iChar] != '-' && StrLower[iChar] != '+')
		{
			char Char = StrLower[iChar++];
			F_ASSERT2(Char == FToLower(Char), "All flags should be in lower case");
			FlagStr += Char;
		}

		// Find flag string in lookup table
		if (FlagStr == "all")
		{
			if (Op == '+')
				rValue = ~0;
			else
				rValue = 0;
		}
		else
		{
			bool bFlagFound = false;
			for (int iTbl = 0; ppTbl[iTbl] != 0x0; iTbl++)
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
				FTraceMessageDebugOnly("[FPropertyTree] '%s' is not a valid flag\n", FlagStr.GetPtr());
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStringLower
// Description: String that always constructs in lower case
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStringLower : public FString
{
public:
	// Creates a zero-length string
	FStringLower() { }
	// Creates a string from a null terminated char array
	FStringLower(const char* pString) : FString(pString) { this->ToLowerCase(); }
	// Creates a copy of another string
	FStringLower(const FString& String) : FString(String) { this->ToLowerCase(); }
	// Creates a copy of another string
	FStringLower(const FStaticString& String) : FString(String) { this->ToLowerCase(); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStringUpper
// Description: String that always constructs in upper case
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStringUpper : public FString
{
public:
	// Creates a zero-length string
	FStringUpper() { }
	// Creates a string from a null terminated char array
	FStringUpper(const char* pString) : FString(pString) { this->ToUpperCase(); }
	// Creates a copy of another string
	FStringUpper(const FString& String) : FString(String) { this->ToUpperCase(); }
	// Creates a copy of another string
	FStringUpper(const FStaticString& String) : FString(String) { this->ToUpperCase(); }
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStringHash
// Description: 32-bit hashed string
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStringHash
{
public:
	FStringHash();
	FStringHash(uint32 Hash) { m_Hash = Hash; }
	FStringHash(const char* pStr);
	FStringHash(const FString& Str);

	operator uint32 () { return m_Hash; }
	operator const uint32 () const { return m_Hash; }
	void operator = (const FStringHash& Other) { m_Hash = Other.m_Hash; }
	bool operator < (const FStringHash& Other) const { return m_Hash < Other.m_Hash; }
	bool operator == (const FStringHash& Other) const { return m_Hash == Other.m_Hash; }

private:
	uint32 m_Hash;
#ifdef F_CONFIG_DEBUG
	FString m_String;
#endif
};

// Easy printf style string construction
#define FStringFormat FString().Format
