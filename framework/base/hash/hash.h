// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/string.h>

namespace FHashInternal
{
	// ----------------------------------------------------------------
	// Function:	Hash32
	// Description: Bob Jenkins's one-at-a-time hash
	// ----------------------------------------------------------------	
	constexpr uint32 Hash32(const void* pData, int nBytes)
	{
		const uint8* pBytes = (const uint8*)pData;
		uint32 Hash = 0;
		for (int i = 0; i < nBytes; ++i)
		{
			Hash += pBytes[i];
			Hash += (Hash << 10);
			Hash ^= (Hash >> 6);
		}
		Hash += (Hash << 3);
		Hash ^= (Hash >> 11);
		Hash += (Hash << 15);
		return Hash;
	}

	// ----------------------------------------------------------------
	// Function:	Hash32
	// Description: Bob Jenkins's one-at-a-time hash
	// ----------------------------------------------------------------	
	constexpr uint32 Hash32(const char* pString)
	{
		uint32 Hash = 0;
		while (*pString)
		{
			Hash += (uint8)(*pString++);
			Hash += (Hash << 10);
			Hash ^= (Hash >> 6);
		}
		Hash += (Hash << 3);
		Hash ^= (Hash >> 11);
		Hash += (Hash << 15);
		return Hash;
	}
}

// Hash value of an empty string
constexpr uint32 F_HASH32_EMPTYSTRING = FHashInternal::Hash32("");

// ----------------------------------------------------------------
// Function:	FHash32
// Description: N/A
// ----------------------------------------------------------------
constexpr uint32 FHash32(const void* pData, int nBytes)
{
	return FHashInternal::Hash32(pData, nBytes);
}

// ----------------------------------------------------------------
// Function:	FHash32
// Description: N/A
// ----------------------------------------------------------------
constexpr uint32 FHash32(const FString& Str)
{
	return FHashInternal::Hash32(Str.GetPtr(), Str.GetLength());
}
