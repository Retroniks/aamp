// ----------------------------------------------------------------
// File: memorymanager.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <new>

#ifdef F_ENABLE_MEMDEBUG

//inline void* operator new		(size_t Size)	{ F_BREAKPOINT; return nullptr; } // !!! Use 'FNew' not 'new' !!!
//inline void* operator new []	(size_t Size)	{ F_BREAKPOINT; return nullptr; } // !!! Use 'FNew' not 'new' !!!

void* operator new				(size_t Size, const char* pFile, int Line);
void* operator new []			(size_t Size, const char* pFile, int Line);

void operator delete			(void* pPtr) noexcept;
void operator delete []			(void* pPtr) noexcept;

#undef							new
#undef							delete

#define FNew					new (__FILE__, __LINE__)
#define FPlacementNew			new
#define FDelete					delete
#define FDeleteArray			delete []

#else

#define FNew					new
#define FPlacementNew			new
#define FDelete					delete
#define FDeleteArray			delete []

#endif

#define F_SAFEDELETE(p)			{ FDelete p; p = nullptr; }
#define F_SAFEARRAYDELETE(p)	{ FDelete [] p; p = nullptr; }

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
