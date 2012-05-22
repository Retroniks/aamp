// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "base.h"

// Bob Jenkins's one-at-a-time hash
uint32 FHash32_(const class FString&);

// Compile-time implementation in release builds
#ifdef F_CONFIG_RELEASE
	F_FORCEINLINE uint32 FHash32_(const char (&Str)[1])
	{
		// Empty string
		return 0;
	}
	template <int N>
	F_FORCEINLINE uint32 FHash32_(const char (&Str)[N])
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
#endif

// Hash functions
uint32 FHash32(const char* pString);
uint32 FHash32(const class FString&);
uint32 FHash32(const class FStaticString&);

uint64 FHash64(const char* pString);
uint64 FHash64(const class FString&);
uint64 FHash64(const class FStaticString&);
