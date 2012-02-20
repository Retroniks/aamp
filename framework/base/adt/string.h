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

	const char* GetPtr() const { return m_pString; }
	int GetLength() const;
	int GetInt() const;
	bool GetBool() const;
	fp32 GetFloat() const;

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

	// Parse string as an integer
	int GetInt() const;
	// Parse string as a float
	fp32 GetFloat() const;
	// Parse string as a boolean
	bool GetBool() const;
	// Returns a lowercase copy of the string
	FString GetLowerCase() const;
	// Returns a uppercase copy of the string
	FString GetUpperCase() const;
	// Returns the substring [iStart, iEnd)
	FString GetSubString(int iStart, int iEnd = -1) const;
	// Returns the substring from begining to the separator and advances the start position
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

	void operator = (const FString&);
	bool operator == (const char*) const;
	bool operator == (const FString&) const;
	bool operator != (const FString&) const;
	bool operator < (const FString&) const;
	bool operator > (const FString&) const;
	void operator += (char);
	void operator += (const FString&);
	FString operator + (char) const;
	FString operator + (const FString&) const;
	friend FString operator + (const char* pString1, const FString& String2)		{ return FString(pString1) + String2; }

	F_FORCEINLINE char			operator [] (int i) const							{ return m_Array[i]; }
	F_FORCEINLINE char&			operator [] (int i)									{ return m_Array[i]; }

	F_FORCEINLINE int			GetLength() const									{ return m_Array.GetLength()-1; }
	F_FORCEINLINE char&			GetFirst()											{ return m_Array.GetFirst(); }
	F_FORCEINLINE char&			GetLast()											{ return m_Array[GetLength()-1]; }
	F_FORCEINLINE const char&	GetFirst() const									{ return m_Array.GetFirst(); }
	F_FORCEINLINE const char&	GetLast() const										{ return m_Array[GetLength()-1]; }
	F_FORCEINLINE const char*	GetPtr() const										{ return m_Array.GetPtr(); }
	F_FORCEINLINE char*			GetPtr()											{ return m_Array.GetPtr(); }

	friend FInputStream& operator >> (FInputStream& s, FString& o);
	friend FOutputStream& operator << (FOutputStream& s, const FString& o);

protected:
	FArrayInplacePOD<char, 64 - sizeof(FArray<char, true>)> m_Array;
};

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

// Easy printf style string construction
#define FStringFormat FString().Format
