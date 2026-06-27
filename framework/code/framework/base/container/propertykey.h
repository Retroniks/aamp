// ----------------------------------------------------------------
// File: propertykey.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hashtraits.h>
#include <framework/base/container/string.h>

// ----------------------------------------------------------------
// Class:		FHashKey
// Description:	uint32 wrapper
// ----------------------------------------------------------------
class FHashKey
{
public:
	F_INLINE FHashKey() : m_Hash(F_HASH32_EMPTYSTRING) { }
	F_INLINE explicit FHashKey(uint32 Hash) : m_Hash(Hash) { }
	F_INLINE FHashKey(const FString& Str);
	template <int N> F_INLINE FHashKey(const char (&Str)[N]);

	F_INLINE uint32 GetHash() const { return m_Hash; }
	F_INLINE bool IsValidKey() const { return m_Hash != F_HASH32_EMPTYSTRING; }
	F_INLINE bool IsEmptyKey() const { return m_Hash == F_HASH32_EMPTYSTRING; }
	F_INLINE bool operator < (const FHashKey& Other) const { return m_Hash < Other.m_Hash; }
	F_INLINE bool operator == (const FHashKey& Other) const { return m_Hash == Other.m_Hash; }

	static FHashKey GenerateSequential(int Index) { return FHashKey(Index); }

private:
	uint32 m_Hash;
#ifdef F_DEBUG
	FString m_String;
#endif
};

// ----------------------------------------------------------------
// Function:	FHashKey
// Description:	N/A
// ----------------------------------------------------------------
FHashKey::FHashKey(const FString& Str)
{
	const FString StrUpper = Str.GetUpperCase();
	m_Hash = FHash32(StrUpper);
#ifdef F_DEBUG
	m_String = StrUpper;
#endif
}

// ----------------------------------------------------------------
// Function:	FHashKey
// Description:	N/A
// ----------------------------------------------------------------
template <int N>
FHashKey::FHashKey(const char (&Str)[N])
{
#ifdef F_ENABLE_ASSERT
	// Make sure keys have correct casing
	for (int i = 0; i < N; i++)
		F_ASSERT_MSG(!FStringTools::IsLower(Str[i]), "Keys must be in uppercase");
#endif

	m_Hash = FHash32(Str);
#ifdef F_DEBUG
	m_String = Str;
#endif
}

// ----------------------------------------------------------------
// Class:		FStringKeyUpper
// Description:	N/A
// ----------------------------------------------------------------
class FStringKeyUpper : public FStringUpper
{
public:
	F_INLINE FStringKeyUpper() : FStringUpper() { }
	F_INLINE FStringKeyUpper(const char* pStr) : FStringUpper(pStr) { }
	F_INLINE FStringKeyUpper(const FString& Str) : FStringUpper(Str) { }
	F_INLINE FStringKeyUpper(const FStaticString& Str) : FStringUpper(Str) { }

	static FStringKeyUpper GenerateSequential(int Index);
};

// ----------------------------------------------------------------
// Class:		FStringKey
// Description:	N/A
// ----------------------------------------------------------------
class FStringKey : public FString
{
public:
	F_INLINE FStringKey() : FString() {}
	F_INLINE FStringKey(const char* pStr) : FString(pStr) {}
	F_INLINE FStringKey(const FString& Str) : FString(Str) {}
	F_INLINE FStringKey(const FStaticString& Str) : FString(Str) { }

	static FStringKey GenerateSequential(int Index);
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FHashKey>
// Description:	Specialization for FHashKey (already contains hash)
// ----------------------------------------------------------------
template <>
struct FHashTraits<FHashKey>
{
	static F_INLINE uint32 Hash(const FHashKey& Key) { return Key.GetHash(); }
	static F_INLINE bool IsEqual(const FHashKey& A, const FHashKey& B) { return A == B; }
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FStringKey>
// Description:	Specialization for FStringKey
// ----------------------------------------------------------------
template <>
struct FHashTraits<FStringKey>
{
	static F_INLINE uint32 Hash(const FStringKey& Key) { return FHash32(Key); }
	static F_INLINE bool IsEqual(const FStringKey& A, const FStringKey& B) { return A == B; }
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FStringKeyUpper>
// Description:	Specialization for FStringKeyUpper
// ----------------------------------------------------------------
template <>
struct FHashTraits<FStringKeyUpper>
{
	static F_INLINE uint32 Hash(const FStringKeyUpper& Key) { return FHash32(Key); }
	static F_INLINE bool IsEqual(const FStringKeyUpper& A, const FStringKeyUpper& B) { return A == B; }
};
