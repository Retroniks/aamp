// ----------------------------------------------------------------
// File: memory.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Function:	FMemory
// Description: N/A
// ----------------------------------------------------------------
class FMemory
{
public:
	// Alloc system memory
	static void* Alloc(uint Size);
	// Free system memory
	static void Free(void*);
	// Alloc aligned system memory
	static void* AllocAligned(uint Size, uint Alignment);
	// Free aligned system memory
	static void FreeAligned(void*);

	// Fill memory range with zeros
	static void Zero(void* pDest, int Size);
	// Fill memory range with zeros
	template <typename T> static void Zero(T& rDest) { FMemory::Zero(&rDest, sizeof(T)); }
	// Fill memory range with the specified byte value
	static void Fill(void* pDest, int Size, uint8 Pattern);
	// Fill memory range with the specified byte value
	template <typename T> static void Fill(T* pDest, uint8 Pattern) { FMemory::Fill(pDest, sizeof(T), Pattern); }
	// Copy memory range from pSrc to pDest
	template <typename T> static void Copy(T& rDest, const T& rSrc) { FMemory::Copy(&rDest, &rSrc, sizeof(T)); }
	// Copy memory range from pSrc to pDest
	static void Copy(void* pDest, const void* pSrc, int Size);
	// Move memory range from pSrc to pDest
	static void Move(void* pDest, const void* pSrc, int Size);
	// Compares two memory ranges. See std::memcmp
	static int Compare(const void* pPtr0, const void* pPtr1, int Size);
	// Compares two memory ranges for equality
	static bool IsEqual(const void* pPtr0, const void* pPtr1, int Size);
};
