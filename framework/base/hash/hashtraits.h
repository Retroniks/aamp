// ----------------------------------------------------------------
// File: hashtraits.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "hash.h"

// ----------------------------------------------------------------
// Struct:		FHashTraits
// Description:	Default hash trait for types
// ----------------------------------------------------------------
template <typename TKey>
struct FHashTraits
{
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<const char*>
// Description:	Specialization for const char*
// ----------------------------------------------------------------
template <>
struct FHashTraits<const char*>
{
	static F_INLINE uint32 Hash(const char* pKey) { return FHash32(pKey); }
	static F_INLINE bool IsEqual(const char* pA, const char* pB) { return FStringTools::Compare(pA, pB) == 0; }
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FString>
// Description:	Specialization for FString
// ----------------------------------------------------------------
template <>
struct FHashTraits<FString>
{
	static F_INLINE uint32 Hash(const FString& Key) { return FHash32(Key); }
	static F_INLINE bool IsEqual(const FString& A, const FString& B) { return A == B; }
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FStaticString>
// Description:	Specialization for FStaticString
// ----------------------------------------------------------------
template <>
struct FHashTraits<FStaticString>
{
	static F_INLINE uint32 Hash(const FStaticString& Key) { return FHash32(Key); }
	static F_INLINE bool IsEqual(const FStaticString& A, const FStaticString& B) { return A == B; }
};
