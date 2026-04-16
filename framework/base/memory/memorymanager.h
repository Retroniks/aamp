// ----------------------------------------------------------------
// File: memorymanager.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <new>

#if defined F_ENABLE_MEMDEBUG
#	if defined F_COMPILER_CLANG
#		define F_NEW_DELETE_NOEXCEPT noexcept
#	else
#		define F_NEW_DELETE_NOEXCEPT
#	endif

	void* operator new				(size_t Size);
	void* operator new []			(size_t Size);
	void* operator new				(size_t Size, const char* pFile, int Line) F_NEW_DELETE_NOEXCEPT;
	void* operator new []			(size_t Size, const char* pFile, int Line) F_NEW_DELETE_NOEXCEPT;
	void operator delete			(void* pPtr) F_NEW_DELETE_NOEXCEPT;
	void operator delete []			(void* pPtr) F_NEW_DELETE_NOEXCEPT;

	//void* DebugAlloc(uint Size, const char* pFile, int Line, bool bArray);
	//void DebugFree(void* pPtr, bool bArray);

//#	define malloc(x)				DebugAlloc(x, __FILE__, __LINE__, false)
//#	define free(x)					DebugFree(x, false)
	// TODO: calloc, realloc, _mm_malloc, _mm_free

#	define F_DEBUG_NEW				new (__FILE__, __LINE__)
#	define new						F_DEBUG_NEW
#else
#	define F_DEBUG_NEW				new
#endif

// alloca
#if defined F_COMPILER_CL
#	define FAllocStack(Type, Num) (Type*)_alloca(Num * sizeof(Type))
#	define FAllocStackAligned(Type, Num, Alignment) (Type*)(((pint)_alloca(Num * sizeof(Type) + Alignment - 1) + (Alignment - 1)) & ~(Alignment - 1))
#else
#	define FAllocStack(Type, Num) (Type*)__builtin_alloca(Num * sizeof(Type))
#	define FAllocStackAligned(Type, Num, Alignment) (Type*)__builtin_alloca_with_align(Num * sizeof(Type), 8 * Alignment)
#endif

#define F_ALLOW_PLACEMENT_NEW() \
	template <typename T> friend T* FPlacementNew(void*) noexcept; \
	template <typename T> friend T* FPlacementNew(void* pWhere, T&& DefaultValue) noexcept; \
	template <typename T> friend T* FPlacementNew(void* pWhere, const T& DefaultValue) noexcept; \
	template <typename T, typename... TArgs> friend T* FPlacementNew(void* pWhere, TArgs&&... Args) noexcept

namespace NMemoryManager
{
struct SMemoryStats
{
	uint32		m_HeapSize;
	uint32		m_nAllocations;
};

#ifdef F_ENABLE_MEMDEBUG
void			Initialize();
void			Finalize();
void 			GetMemoryStats(SMemoryStats& rStats);
int  			DumpAllocations();
bool			ValidateMemory();
#else
inline void		Initialize() { }
inline void		Finalize() { }
inline void		GetMemoryStats(int& rAllocations, int& rHeapSize) { rAllocations = rHeapSize = 0; }
inline int	 	DumpAllocations() { return 0; }
inline bool 	ValidateMemory() { return true; }
#endif
}

template <typename T>
struct FDefaultDeleter
{
	static void Delete(const T* pPtr) { delete pPtr; }
};
