// ----------------------------------------------------------------
// File: stringhash.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/base/container/staticstring.h>
#include "hashtraits.h"

// ----------------------------------------------------------------
// Class:		FStringHash
// Description:	32-bit hashed string
// ----------------------------------------------------------------
class FStringHash
{
#ifdef F_ENABLE_STRINGHASH_DEBUG
	class LDebugString
	{
		static constexpr int MAX_LENGTH = 32;

	public:
		// Construct empty string
		constexpr LDebugString() : m_aData{} {}
		// Construct from C-string
		constexpr LDebugString(const char* pStr) : m_aData{}
		{
			if (pStr)
			{
				for (int i = 0; i < MAX_LENGTH - 1 && pStr[i] != '\0'; ++i)
					m_aData[i] = pStr[i];
			}
		}
		// Returns pointer to the string
		constexpr const char* GetPtr() const { return m_aData; }

	private:
		char m_aData[MAX_LENGTH];
	};
#endif

public:
	using LHashType = uint32;

	// Constructs an empty string hash
	constexpr FStringHash();
	// Constructs a string hash from a null terminated char array
	constexpr FStringHash(const char* pStr);
	// Constructs a string hash from a precomputed hash value
	constexpr explicit FStringHash(LHashType Hash);
	// Constructs a string hash from an FString
	FStringHash(const FString& Str);
	// Constructs a string hash from an FStaticString
	FStringHash(const FStaticString& Str);
	// Deleted null pointer constructor
	FStringHash(decltype(nullptr)) = delete;

	// Comparison operator
	F_INLINE constexpr bool operator < (const FStringHash& Other) const { return m_Hash < Other.m_Hash; }
	// Comparison operator
	F_INLINE constexpr bool operator > (const FStringHash& Other) const { return m_Hash > Other.m_Hash; }
	// Comparison operator
	F_INLINE constexpr bool operator == (const FStringHash& Other) const { return m_Hash == Other.m_Hash; }
	// Comparison operator
	F_INLINE constexpr bool operator != (const FStringHash& Other) const { return m_Hash != Other.m_Hash; }

	// Returns true if the string is empty
	F_INLINE constexpr bool IsEmpty() const { return m_Hash == F_HASH32_EMPTYSTRING; }
	// Returns true if the string is non-empty
	F_INLINE constexpr bool IsSet() const { return m_Hash != F_HASH32_EMPTYSTRING; }
	// Returns the 32-bit hash value
	F_INLINE constexpr LHashType GetHash() const { return m_Hash; }

#ifdef F_ENABLE_STRINGHASH_DEBUG
	// Returns the original string and might be truncated
	F_INLINE const char* GetDebugString() const { return m_String.GetPtr(); }
#else
	// Returns a dummy string when the debug string is disabled
	F_INLINE const char* GetDebugString() const { return ""; }
#endif

private:
	LHashType m_Hash;

#ifdef F_ENABLE_STRINGHASH_DEBUG
	LDebugString m_String;
#endif
};

// ----------------------------------------------------------------
// Function:	FStringHash
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE constexpr FStringHash::FStringHash()
#ifdef F_ENABLE_STRINGHASH_DEBUG
	: m_String("")
#endif
{
	m_Hash = F_HASH32_EMPTYSTRING;
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE constexpr FStringHash::FStringHash(const char* pStr)
#ifdef F_ENABLE_STRINGHASH_DEBUG
	: m_String(pStr)
#endif
{
	m_Hash = FHash32(pStr);
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE constexpr FStringHash::FStringHash(LHashType Hash)
#ifdef F_ENABLE_STRINGHASH_DEBUG
	: m_String("")
#endif
{
	m_Hash = Hash;
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE FStringHash::FStringHash(const FString& Str)
#ifdef F_ENABLE_STRINGHASH_DEBUG
	: m_String(Str.GetPtr())
#endif
{
	m_Hash = FHash32(Str);
}

// ----------------------------------------------------------------
// Function:	FStringHash
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE FStringHash::FStringHash(const FStaticString& Str)
#ifdef F_ENABLE_STRINGHASH_DEBUG
	: m_String(Str.GetPtr())
#endif
{
	m_Hash = FHash32(Str);
}

// ----------------------------------------------------------------
// Struct:		FHashTraits<FStringHash>
// Description:	Specialization for FStringHash (already contains hash)
// ----------------------------------------------------------------
template <>
struct FHashTraits<FStringHash>
{
	static F_INLINE uint32 Hash(const FStringHash& Key) { return Key.GetHash(); }
	static F_INLINE bool IsEqual(const FStringHash& A, const FStringHash& B) { return A == B; }
};
