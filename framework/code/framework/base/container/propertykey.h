// ----------------------------------------------------------------
// File: propertykey.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hashtraits.h>
#include <framework/base/hash/stringhash.h>
#include <framework/base/container/string.h>

// ----------------------------------------------------------------
// Class:		FHashKey
// Description:	Case-insensitive FStringHash, canonicalized to uppercase
// ----------------------------------------------------------------
class FHashKey : public FStringHash
{
	template <int N>
	class LUpperCaseLiteral
	{
	public:
		// Construct from a char array
		constexpr LUpperCaseLiteral(const char(&Str)[N]) : m_aData{}
		{
			for (int i = 0; i < N; i++)
				m_aData[i] = (Str[i] >= 'a' && Str[i] <= 'z') ? char(Str[i] - ('a' - 'A')) : Str[i];
		}
		// Returns pointer to the uppercased string
		constexpr const char* GetPtr() const { return m_aData; }

	private:
		char m_aData[N];
	};

public:
	// Constructs an empty key
	constexpr FHashKey() = default;
	// Constructs a key from a precomputed hash value
	F_INLINE constexpr explicit FHashKey(LHashType Hash) : FStringHash(Hash) { }
	// Constructs a key from a string literal, uppercased at compile time
	template <int N> F_INLINE constexpr FHashKey(const char (&Str)[N]) : FStringHash(LUpperCaseLiteral<N>(Str).GetPtr()) { }
	// Constructs a key from an FString, uppercased before hashing
	F_INLINE FHashKey(const FString& Str) : FStringHash(FStringUpper(Str)) { }

	// Returns true if the key is non-empty
	F_INLINE constexpr bool IsValidKey() const { return IsSet(); }
	// Returns true if the key is empty
	F_INLINE constexpr bool IsEmptyKey() const { return IsEmpty(); }

	// Returns a key for an unnamed property map entry, using the index directly as the hash
	static constexpr FHashKey GenerateSequential(int Index) { return FHashKey(LHashType(Index)); }
};

// ----------------------------------------------------------------
// Class:		FStringKeyUpper
// Description:	Case-insensitive property map key, canonicalized to uppercase
// ----------------------------------------------------------------
class FStringKeyUpper : public FStringUpper
{
public:
	// Constructs an empty key
	F_INLINE FStringKeyUpper() : FStringUpper() { }
	// Constructs a key from a null terminated char array, uppercased
	F_INLINE FStringKeyUpper(const char* pStr) : FStringUpper(pStr) { }
	// Constructs a key from an FString, uppercased
	F_INLINE FStringKeyUpper(const FString& Str) : FStringUpper(Str) { }
	// Constructs a key from an FStaticString, uppercased
	F_INLINE FStringKeyUpper(const FStaticString& Str) : FStringUpper(Str) { }

	// Returns a key for an unnamed property map entry, the index formatted as a string
	static FStringKeyUpper GenerateSequential(int Index);
};

// ----------------------------------------------------------------
// Class:		FStringKey
// Description:	Case-sensitive property map key, retains the original string
// ----------------------------------------------------------------
class FStringKey : public FString
{
public:
	// Constructs an empty key
	F_INLINE FStringKey() : FString() {}
	// Constructs a key from a null terminated char array
	F_INLINE FStringKey(const char* pStr) : FString(pStr) {}
	// Constructs a key from an FString
	F_INLINE FStringKey(const FString& Str) : FString(Str) {}
	// Constructs a key from an FStaticString
	F_INLINE FStringKey(const FStaticString& Str) : FString(Str) { }

	// Returns a key for an unnamed property map entry, the index formatted as a string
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
