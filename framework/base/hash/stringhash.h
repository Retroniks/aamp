// ----------------------------------------------------------------
// File: stringhash.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include "hash.h"

// ----------------------------------------------------------------
// Class:		FStringHash
// Description: 32-bit hashed string
// ----------------------------------------------------------------
class FStringHash
{
public:
	F_FORCEINLINE FStringHash() : m_Hash(F_HASH32_EMPTYSTRING) { }
	F_FORCEINLINE FStringHash(uint32 Hash) { m_Hash = Hash; }
	F_FORCEINLINE FStringHash(const FString& Str);
	F_FORCEINLINE FStringHash(const FStaticString& Str);
	template <int N> F_FORCEINLINE FStringHash(const char (&Str)[N]);

	F_FORCEINLINE operator uint32 () { return m_Hash; }
	F_FORCEINLINE operator uint32 () const { return m_Hash; }
	F_FORCEINLINE bool operator < (const FStringHash& Other) const { return m_Hash < Other.m_Hash; }
	F_FORCEINLINE bool operator > (const FStringHash& Other) const { return m_Hash > Other.m_Hash; }
	F_FORCEINLINE bool operator == (const FStringHash& Other) const { return m_Hash == Other.m_Hash; }

#ifdef F_CONFIG_DEBUG
	const FString& GetString() const { return m_String; }
#endif

private:
	uint32 m_Hash;
#ifdef F_CONFIG_DEBUG
	FString m_String;
#endif
};

// ----------------------------------------------------------------
// Function:	FStringHash
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE FStringHash::FStringHash(const FString& Str)
{
	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE FStringHash::FStringHash(const FStaticString& Str)
{
	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description: N/A
// ----------------------------------------------------------------
template <int N>
F_FORCEINLINE FStringHash::FStringHash(const char (&Str)[N])
{
	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}
