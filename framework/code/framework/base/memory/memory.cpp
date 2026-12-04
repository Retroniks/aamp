// ----------------------------------------------------------------
// File: memory.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstring>
#include <cstdlib>
#include "memory.h"

// Sanitizers replace the global allocation operators
#if !defined F_SANITIZE_THREAD && !defined F_SANITIZE_ADDRESS
#include "memoryoperators.inl"
#endif

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
void* FMemory::Alloc(size_t Size)
{
	return malloc(Size);
}

// ----------------------------------------------------------------
// Function:	Free
// Description:	N/A
// ----------------------------------------------------------------
void FMemory::Free(void* pPointer)
{
	return free(pPointer);
}

// ----------------------------------------------------------------
// Function:	AllocAligned
// Description:	N/A
// ----------------------------------------------------------------
void* FMemory::AllocAligned(size_t Size, size_t Alignment)
{
#ifdef F_PLATFORM_WINDOWS
	return _aligned_malloc(Size, Alignment);
#else
	return aligned_alloc(Alignment, FAlignUp(Size, Alignment));
#endif
}

// ----------------------------------------------------------------
// Function:	FreeAligned
// Description:	N/A
// ----------------------------------------------------------------
void FMemory::FreeAligned(void* pPointer)
{
#ifdef F_PLATFORM_WINDOWS
	return _aligned_free(pPointer);
#else
	return free(pPointer);
#endif
}

// ----------------------------------------------------------------
// Function:	Zero
// Description:	N/A
// ----------------------------------------------------------------
void FMemory::Zero(void* pDest, size_t Size)
{
	memset(pDest, 0, Size);
}

// ----------------------------------------------------------------
// Function:	Fill
// Description:	N/A
// ----------------------------------------------------------------
void FMemory::Fill(void* pDest, size_t Size, uint8 Value)
{
	memset(pDest, Value, Size);
}

// ----------------------------------------------------------------
// Function:	Copy
// Description:	N/A
// ----------------------------------------------------------------
void FMemory::Copy(void* pDest, const void* pSrc, size_t Size)
{
//	F_ASSERT_MSG((pSrc < pDest || pSrc >= (int8*)pDest+Size) && (pDest < pSrc || pDest >= (int8*)pSrc+Size), "Source and destination range can not overlap");
	memcpy(pDest, pSrc, Size);
}

// ----------------------------------------------------------------
// Function:	Move
// Description:	N/A
// ----------------------------------------------------------------
void FMemory::Move(void* pDest, const void* pSrc, size_t Size)
{
	memmove(pDest, pSrc, Size);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description:	N/A
// ----------------------------------------------------------------
int FMemory::Compare(const void* pPtr0, const void* pPtr1, size_t Size)
{
	return memcmp(pPtr0, pPtr1, Size);
}

// ----------------------------------------------------------------
// Function:	IsEqual
// Description:	N/A
// ----------------------------------------------------------------
bool FMemory::IsEqual(const void* pPtr0, const void* pPtr1, size_t Size)
{
	return memcmp(pPtr0, pPtr1, Size) == 0;
}
