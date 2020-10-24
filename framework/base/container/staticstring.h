// ----------------------------------------------------------------
// File: staticstring.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FStaticString
// Description: N/A
// ----------------------------------------------------------------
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

	// Interpreters the string as an integral value
	int32 ParseInt32() const;
	// Interpreters the string as an integral value
	int64 ParseInt64() const;
	// Interpreters the string as an boolean value
	bool ParseBool() const;
	// Interpreters the string as an floating point value
	fp32 ParseFloat() const;

	// Returns true if the string is empty
	bool IsEmpty() const { return m_pString == nullptr || *m_pString == 0; }
	// Returns the number of characters in this string
	int GetLength() const;
	// Returns the pointer to the content of the string
	const char* GetPtr() const { return m_pString; }

private:
	const char*	m_pString;
};
