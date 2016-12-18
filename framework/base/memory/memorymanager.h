// ----------------------------------------------------------------
// File: memorymanager.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// TODO: Refactor this file .h/.cpp entirely

void* operator new (size_t Size, void* pPtr);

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

#	define F_DEBUG_NEW				new (__FILE__, __LINE__)
#	define new						F_DEBUG_NEW
#else
#	define F_DEBUG_NEW				new
#endif

// alloca
#if defined F_COMPILER_CL
#	pragma warning(disable : 6255) // _alloca indicates failure by raising a stack overflow exception. Consider using _malloca instead
	extern "C" void* _alloca(size_t);
#	define FAllocStack(Type, Num) (Type*)_alloca(FAlignUp((Num) * sizeof(Type), 16))
#else
	extern "C" void* alloca(size_t);
#	define FAllocStack(Type, Num) (Type*)__builtin_alloca(FAlignUp((Num) * sizeof(Type), 16))
#endif


template <typename T>
F_FORCEINLINE T* FPlacementNew(void* pWhere)
{
#	undef new
	return new (pWhere) T;
#	define new F_DEBUG_NEW
}

template <typename T>
F_FORCEINLINE T* FPlacementNew(void* pWhere, const T& DefaultValue)
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(DefaultValue);
#	define new F_DEBUG_NEW
}

template <typename T>
F_FORCEINLINE T* FPlacementNew(void* pWhere, T&& DefaultValue)
{
#	pragma push_macro("new")
#	undef new
	return new (pWhere) T(FRValueCast(DefaultValue));
#	define new F_DEBUG_NEW
}

#define F_ALLOW_PLACEMENT_NEW() \
	template <typename T> friend T* FPlacementNew(void*); \
	template <typename T> friend T* FPlacementNew(void* pWhere, const T& DefaultValue)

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