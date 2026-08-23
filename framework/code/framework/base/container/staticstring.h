// ----------------------------------------------------------------
// File: staticstring.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FStaticString
// Description:	Lightweight non-owning wrapper around a const char pointer
// ----------------------------------------------------------------
class FStaticString
{
public:
	// Constructs an empty string
	constexpr FStaticString() : m_pString("") {}
	// Constructs a string from a null terminated char array
	constexpr FStaticString(const char* pString) : m_pString(pString) { F_ASSERT(pString != nullptr); }
	// Constructs a copy of another string
	constexpr FStaticString(const FStaticString& String) : m_pString(String.GetPtr()) {}
	// Deleted null pointer constructor
	constexpr FStaticString(decltype(nullptr)) = delete;

	// Assign from FStaticString
	constexpr void operator = (const FStaticString& String) { m_pString = String.m_pString; }
	// Returns true if the two strings are equal, otherwise false
	bool operator == (const FStaticString&) const;
	// Returns true if the two strings are non-equal, otherwise false
	bool operator != (const FStaticString&) const;
	// Accesses an individual character
	char operator [] (int) const;

	// Interpreters the string as an integral value
	int32 ParseInt32() const;
	// Interpreters the string as an integral value
	int64 ParseInt64() const;
	// Interpreters the string as an boolean value
	bool ParseBool() const;
	// Interpreters the string as a 32-bit floating point value
	float32 ParseFloat32() const;
	// Interpreters the string as a 64-bit floating point value
	float64 ParseFloat64() const;

	// Returns the number of characters in this string
	constexpr int GetLength() const;
	// Returns true if the string is empty
	constexpr bool IsEmpty() const { return *m_pString == 0; }
	// Returns the pointer to the content of the string
	constexpr const char* GetPtr() const { return m_pString; }

private:
	const char*	m_pString;
};

// ----------------------------------------------------------------
// Function:	GetLength
// Description:	N/A
// ----------------------------------------------------------------
constexpr int FStaticString::GetLength() const
{
	int Length = 0;
	while (m_pString[Length])
		Length++;

	return Length;
}
