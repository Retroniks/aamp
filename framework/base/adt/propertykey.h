// ----------------------------------------------------------------
// File: propertykey.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash.h>
#include <framework/base/adt/string.h>

// ----------------------------------------------------------------
// Class:		FHashKey
// Description: uint32 wrapper
// ----------------------------------------------------------------
class FHashKey
{
public:
	F_FORCEINLINE FHashKey() : m_Hash(F_HASH32_EMPTYSTRING) { }
	F_FORCEINLINE FHashKey(uint32 Hash) : m_Hash(Hash) { }
	F_FORCEINLINE FHashKey(const char* pStr);
	F_FORCEINLINE FHashKey(const FString& Str);
	template <int N> F_FORCEINLINE FHashKey(const char (&Str)[N]);

	F_FORCEINLINE operator uint32 () { return m_Hash; }
	F_FORCEINLINE operator const uint32 () const { return m_Hash; }
	F_FORCEINLINE bool operator < (const FHashKey& Other) const { return m_Hash < Other.m_Hash; }
	F_FORCEINLINE bool operator == (const FHashKey& Other) const { return m_Hash == Other.m_Hash; }

	static FHashKey GenerateSequential(int Index) { return FHashKey(Index); }

private:
	uint32 m_Hash;
#ifdef F_CONFIG_DEBUG
	FString m_String;
#endif
};

// ----------------------------------------------------------------
// Function:	FHashKey
// Description: N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const FString& Str)
{
	FString StrUpper = Str.GetUpperCase();
	m_Hash = FHash32(StrUpper);
#ifdef F_CONFIG_DEBUG
	m_String = StrUpper;
#endif
}

// ----------------------------------------------------------------
// Function:	FHashKey
// Description: N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const char* pStr)
{
	FString StrUpper = FString(pStr).GetUpperCase();
	m_Hash = FHash32(StrUpper);
#ifdef F_CONFIG_DEBUG
	m_String = StrUpper;
#endif
}

// ----------------------------------------------------------------
// Function:	FHashKey
// Description: N/A
// ----------------------------------------------------------------
template <int N>
FHashKey::FHashKey(const char (&Str)[N])
{
#ifdef F_ENABLE_ASSERT
	// Make sure keys have correct casing
	for (int i = 0; i < N; i++)
		F_ASSERT2(!FIsLower(Str[i]), "Keys must be in uppercase");
#endif

	m_Hash = FHash32(Str);
}

// ----------------------------------------------------------------
// Class:		FStringKey
// Description: N/A
// ----------------------------------------------------------------
class FStringKey : public FStringUpper
{
public:
	FStringKey(const char* pStr) : FStringUpper(pStr) { }
	FStringKey(const FString& Str) : FStringUpper(Str) { }
	FStringKey(const FStaticString& Str) : FStringUpper(Str) { }

	static FStringKey GenerateSequential(int Index);
};
