// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/string.h>
#include "base.h"

#define NEW_HASH
#ifdef NEW_HASH

// Bob Jenkins's one-at-a-time hash
uint32 FHash32(const class FString&);

// Compile-time implementation
F_FORCEINLINE uint32 FHash32(const char (&Str)[1])
{
	// Empty string
	return 0;
}
template <int N>
F_FORCEINLINE uint32 FHash32(const char (&Str)[N])
{
	typedef const char (&LTruncatedString)[N-1];
	uint32 Hash = FHash32Internal((LTruncatedString)Str) + Str[N-2];
	Hash += (Hash << 10);
	Hash ^= (Hash >> 6);
	Hash += (Hash << 3);
	Hash ^= (Hash >> 11);
	Hash += (Hash << 15);
	return Hash;
}
template <int  N>
F_FORCEINLINE uint32 FHash32Internal(const char (&Str)[N])
{
	typedef const char (&LTruncatedString)[N-1];
	uint32 Hash = FHash32Internal((LTruncatedString)Str) + Str[N-2];
	Hash += (Hash << 10);
	Hash ^= (Hash >> 6);
	return Hash;
}
F_FORCEINLINE uint32 FHash32Internal(const char (&Str)[2])
{
	// Single character
	uint32 Hash = Str[0];
	Hash += (Hash << 10);
	Hash ^= (Hash >> 6);
	return Hash;
}

#else

// Hash functions
uint32 FHash32(const char* pString);
uint32 FHash32(const class FString&);
uint32 FHash32(const class FStaticString&);

#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStringHash
// Description: 32-bit hashed string
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStringHash
{
public:
	F_FORCEINLINE FStringHash() : m_Hash(FHash32("")) { }
	F_FORCEINLINE FStringHash(uint32 Hash) { m_Hash = Hash; }
	F_FORCEINLINE FStringHash(const FString& Str);
	template <int N> F_FORCEINLINE FStringHash(const char (&Str)[N]);

	F_FORCEINLINE operator uint32 () { return m_Hash; }
	F_FORCEINLINE operator const uint32 () const { return m_Hash; }
	F_FORCEINLINE void operator = (const FStringHash& Other) { m_Hash = Other.m_Hash; }
	F_FORCEINLINE bool operator < (const FStringHash& Other) const { return m_Hash < Other.m_Hash; }
	F_FORCEINLINE bool operator == (const FStringHash& Other) const { return m_Hash == Other.m_Hash; }

private:
	uint32 m_Hash;
#ifdef F_CONFIG_DEBUG
	FString m_String;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStringHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE FStringHash::FStringHash(const FString& Str)
{
	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStringHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <int N>
F_FORCEINLINE FStringHash::FStringHash(const char (&Str)[N])
{
	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}
