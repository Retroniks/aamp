// ----------------------------------------------------------------
// File: propertykey.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hash.h>
#include <framework/base/container/string.h>

// ----------------------------------------------------------------
// Class:		FHashKey
// Description: uint32 wrapper
// ----------------------------------------------------------------
class FHashKey
{
public:
	F_FORCEINLINE FHashKey() : m_Hash(F_HASH32_EMPTYSTRING) { }
	F_FORCEINLINE FHashKey(uint32 Hash) : m_Hash(Hash) { }
	F_FORCEINLINE FHashKey(const FString& Str);
	template <int N> F_FORCEINLINE FHashKey(const char (&Str)[N]);

	F_FORCEINLINE operator uint32 () { return m_Hash; }
	F_FORCEINLINE operator uint32 () const { return m_Hash; }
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
	const FString StrUpper = Str.GetUpperCase();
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
		F_ASSERT2(!FStringTools::IsLower(Str[i]), "Keys must be in uppercase");
#endif

	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}

// ----------------------------------------------------------------
// Class:		FStringKeyUpper
// Description: N/A
// ----------------------------------------------------------------
class FStringKeyUpper : public FStringUpper
{
public:
	FStringKeyUpper() : FStringUpper() { }
	FStringKeyUpper(const char* pStr) : FStringUpper(pStr) { }
	FStringKeyUpper(const FString& Str) : FStringUpper(Str) { }
	FStringKeyUpper(const FStaticString& Str) : FStringUpper(Str) { }

	static FStringKeyUpper GenerateSequential(int Index);
};

// ----------------------------------------------------------------
// Class:		FStringKey
// Description: N/A
// ----------------------------------------------------------------
class FStringKey : public FString
{
public:
	FStringKey() : FString() { }
	FStringKey(const char* pStr) : FString(pStr) { }
	FStringKey(const FString& Str) : FString(Str) { }
	FStringKey(const FStaticString& Str) : FString(Str) { }

	static FStringKey GenerateSequential(int Index);
};
