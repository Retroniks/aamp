// ----------------------------------------------------------------
// File: hash.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/containers/string.h>
#include "hash.h"

// ----------------------------------------------------------------
// Function:	FHash32
// Description: N/A
// ----------------------------------------------------------------
uint32 FHash32(const void* pData, int nBytes)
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
// Function:	FHash32
// Description: Bob Jenkins's one-at-a-time hash
// ----------------------------------------------------------------
uint32 FHash32(const FString& Str)
{
	return FHash32(Str.GetPtr(), Str.GetLength());
}
