// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FString;

// Hash value of an empty string
const uint32 F_HASH32_EMPTYSTRING = 0;

// Bob Jenkins's one-at-a-time hash
uint32 FHash32(const void* pData, int nBytes);
// Bob Jenkins's one-at-a-time hash for strings
uint32 FHash32(const class FString&);

//////////////////////////////////////////////////////////////////////////
// Compile-time hashing

// ----------------------------------------------------------------
// Function:	FHash32Helper
// Description: Hash 1 character. For compile-time hashing
// ----------------------------------------------------------------
F_FORCEINLINE uint32 FHash32Helper(const char(&Str)[2])
{
	// Single character
	uint32 Hash = Str[0];
	Hash += (Hash << 10);
	Hash ^= (Hash >> 6);
	return Hash;
}

// ----------------------------------------------------------------
// Function:	FHash32Helper
// Description: Hash N character. For compile-time hashing
// ----------------------------------------------------------------
template <int N>
F_FORCEINLINE uint32 FHash32Helper(const char (&Str)[N])
{
	typedef const char (&LTruncatedString)[N-1];
	uint32 Hash = FHash32Helper((LTruncatedString)Str) + Str[N-2];
	Hash += (Hash << 10);
	Hash ^= (Hash >> 6);
	return Hash;
}

// ----------------------------------------------------------------
// Function:	FHash32
// Description: Hash empty string
// ----------------------------------------------------------------
F_FORCEINLINE uint32 FHash32(const char(&Str)[1])
{
	// Empty string
	return 0;
}

// ----------------------------------------------------------------
// Function:	FHash32
// Description: Hash N characters in compile-time if compiled with
//				optimizations on
// ----------------------------------------------------------------
template <int N>
F_FORCEINLINE uint32 FHash32(const char (&Str)[N])
{
	typedef const char (&LTruncatedString)[N-1];
	uint32 Hash = FHash32Helper((LTruncatedString)Str) + Str[N-2];
	Hash += (Hash << 10);
	Hash ^= (Hash >> 6);
	Hash += (Hash << 3);
	Hash ^= (Hash >> 11);
	Hash += (Hash << 15);
	return Hash;
}

// Declare a constant with the value the same as the hash of the variable name
#define F_DECLARE_UNIQUE_CONSTANT(Name) const uint32 F_UNUSED Name = FHash32(#Name)
