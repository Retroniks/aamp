// ----------------------------------------------------------------
// File: stringhash.h
//
// Copyright (C) Marcus Buretorp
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
	F_INLINE FStringHash() : m_Hash(F_HASH32_EMPTYSTRING) { }
	F_INLINE explicit FStringHash(uint32 Hash) { m_Hash = Hash; }
	F_INLINE FStringHash(const FString& Str);
	F_INLINE FStringHash(const FStaticString& Str);
	template <int N> F_INLINE FStringHash(const char (&Str)[N]);

	F_INLINE operator uint32 () { return m_Hash; }
	F_INLINE operator uint32 () const { return m_Hash; }
	F_INLINE bool operator < (const FStringHash& Other) const { return m_Hash < Other.m_Hash; }
	F_INLINE bool operator > (const FStringHash& Other) const { return m_Hash > Other.m_Hash; }
	F_INLINE bool operator == (const FStringHash& Other) const { return m_Hash == Other.m_Hash; }

#ifndef F_RELEASE
	const FString& GetString() const { return m_String; }
#endif

private:
	uint32 m_Hash;
#ifndef F_RELEASE
	FString m_String;
#endif
};

// ----------------------------------------------------------------
// Function:	FStringHash
// Description: N/A
// ----------------------------------------------------------------
F_INLINE FStringHash::FStringHash(const FString& Str)
{
	m_Hash = FHash32(Str);
#ifndef F_RELEASE
	m_String = Str;
#endif
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description: N/A
// ----------------------------------------------------------------
F_INLINE FStringHash::FStringHash(const FStaticString& Str)
{
	m_Hash = FHash32(Str);
#ifndef F_RELEASE
	m_String = Str;
#endif
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description: N/A
// ----------------------------------------------------------------
template <int N>
F_INLINE FStringHash::FStringHash(const char (&Str)[N])
{
	m_Hash = FHash32(Str);
#ifndef F_RELEASE
	m_String = Str;
#endif
}
