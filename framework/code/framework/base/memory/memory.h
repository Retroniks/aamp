// ----------------------------------------------------------------
// File: memory.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <cstddef>
#include <new>
#include <framework/base/base.h>

// Stack allocation
#if defined F_COMPILER_CL
#	define FAllocStack(Type, Num) (Type*)_alloca(Num * sizeof(Type))
#	define FAllocStackAligned(Type, Num, Alignment) (Type*)(((pint)_alloca(Num * sizeof(Type) + Alignment - 1) + (Alignment - 1)) & ~(Alignment - 1))
#else
#	define FAllocStack(Type, Num) (Type*)__builtin_alloca(Num * sizeof(Type))
#	define FAllocStackAligned(Type, Num, Alignment) (Type*)__builtin_alloca_with_align(Num * sizeof(Type), 8 * Alignment)
#endif

// Allow private constructors to be called by FPlacementNew
#define F_ALLOW_PLACEMENT_NEW() \
	template <typename T> friend T* FPlacementNew(void*) noexcept; \
	template <typename T> friend T* FPlacementNew(void* pWhere, T&& DefaultValue) noexcept; \
	template <typename T> friend T* FPlacementNew(void* pWhere, const T& DefaultValue) noexcept; \
	template <typename T, typename... TArgs> friend T* FPlacementNew(void* pWhere, TArgs&&... Args) noexcept

// ----------------------------------------------------------------
// Function:	FMemory
// Description:	N/A
// ----------------------------------------------------------------
class FMemory
{
public:
	// Alloc system memory
	static void* Alloc(size_t Size);
	// Free system memory
	static void Free(void*);
	// Alloc aligned system memory
	static void* AllocAligned(size_t Size, size_t Alignment);
	// Free aligned system memory
	static void FreeAligned(void*);

	// Fill memory range with zeros
	static void Zero(void* pDest, size_t Size);
	// Fill memory range with zeros
	template <typename T> static void Zero(T& rDest) { FMemory::Zero(&rDest, sizeof(T)); }
	// Fill memory range with the specified byte value
	static void Fill(void* pDest, size_t Size, uint8 Value);
	// Fill memory range with the specified byte value
	template <typename T> static void Fill(T* pDest, uint8 Value) { FMemory::Fill(pDest, sizeof(T), Value); }
	// Fill memory range with the specified value
	template <typename T> static void FillAny(void* pDest, size_t Size, T Value);
	// Copy memory range from pSrc to pDest
	template <typename T> static void Copy(T& rDest, const T& rSrc) { FMemory::Copy(&rDest, &rSrc, sizeof(T)); }
	// Copy memory range from pSrc to pDest
	static void Copy(void* pDest, const void* pSrc, size_t Size);
	// Move memory range from pSrc to pDest
	static void Move(void* pDest, const void* pSrc, size_t Size);
	// Compares two memory ranges. See std::memcmp
	static int Compare(const void* pPtr0, const void* pPtr1, size_t Size);
	// Compares two memory ranges for equality
	static bool IsEqual(const void* pPtr0, const void* pPtr1, size_t Size);
};

// ----------------------------------------------------------------
// Function:	FillAny
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FMemory::FillAny(void* pDest, size_t Size, T Value)
{
	F_ASSERT_MSG(Size % sizeof(T) == 0, "Size must be a multiple of sizeof(T)");

	T* pNext = reinterpret_cast<T*>(pDest);
	T const* pEnd = reinterpret_cast<T*>(reinterpret_cast<uint8*>(pNext) + Size);

	// Pray for auto-vectorization
	while (pNext < pEnd)
		*pNext++ = Value;
}

// ----------------------------------------------------------------
// Struct:		FDefaultDeleter
// Description:	Default deleter using operator delete
// ----------------------------------------------------------------
template <typename T>
struct FDefaultDeleter
{
	static void Delete(const T* pPtr) { delete pPtr; }
};
