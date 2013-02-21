// ----------------------------------------------------------------
// File: memorymanager.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ----------------------------------------------------------------

#pragma once

#include <new>

#ifdef F_ENABLE_MEMDEBUG
inline void* operator new		(size_t Size)	{ F_BREAKPOINT; return nullptr; } // !!! Use 'FNew' not 'new' !!!
inline void* operator new []	(size_t Size)	{ F_BREAKPOINT; return nullptr; } // !!! Use 'FNew' not 'new' !!!

void* operator new				(size_t Size, const char* pFile, int Line);
void* operator new []			(size_t Size, const char* pFile, int Line);

void operator delete			(void* pPtr);
void operator delete []			(void* pPtr);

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


enum
{
	F_MEMHEAP_DEFAULT_ALIGN		= 4
};

// ----------------------------------------------------------------
// Class:		FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
class FMemoryAllocatorTLSF
{
	F_DISALLOW_COPY_AND_ASSIGN(FMemoryAllocatorTLSF);

public:
	FMemoryAllocatorTLSF();
	~FMemoryAllocatorTLSF();

	// Create allocator
	void Create(int Size, void* pStorage = nullptr, int DefaultAlignment = F_MEMHEAP_DEFAULT_ALIGN);
	// Verify that the heap is not corrupted
	bool CheckHeap();

	// Allocates n bytes of memory
	void* Alloc(int Size, int Alignment = 0);
	// Free memory
	void Free(void*);
	// Allocate object
	template <typename T> T* New(int Alignment = 0);
	// Delete object
	template <typename T> void Delete(T* pObj);

private:
	void* m_hPool;
	void* m_pSystemStorage;
	uint32 m_DefaultAlignment;
};

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FMemoryAllocatorTLSF::New(int Alignment)
{
	void* pMem = Alloc(sizeof(T), Alignment);
	return FPlacementNew (pMem) T;
}

// ----------------------------------------------------------------
// Function:	Delete
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMemoryAllocatorTLSF::Delete(T* pObj)
{
	pObj->~T();
	Free(pObj);
}

// ----------------------------------------------------------------
// Class:		FMemoryAllocatorLinear
// Description: N/A
// ----------------------------------------------------------------
class FMemoryAllocatorLinear
{
	F_DISALLOW_COPY_AND_ASSIGN(FMemoryAllocatorLinear);

public:
	FMemoryAllocatorLinear();
	~FMemoryAllocatorLinear();

	// Create allocator
	void Create(int Size, int DefaultAlignment = F_MEMHEAP_DEFAULT_ALIGN);
	// Create allocator
	void Create(int Size, void* pStorage, int DefaultAlignment = F_MEMHEAP_DEFAULT_ALIGN);
	// Verify that the heap is not corrupted
	bool CheckHeap() { return true; }

	// Allocates n bytes of memory (THREAD SAFE)
	void* Alloc(int Size, int Alignment = 0);
	// Free function defined for consistency
	void Free(void*) { }
	// Invalidates all allocated memory
	void Rewind() { m_Cursor = 0; }
	// Allocate object
	template <typename T> T* New(int Alignment = 0);
	// Delete object
	template <typename T> void Delete(T* pObj);

	// Returns total size in bytes
	uint32 GetSize() const { return m_Size; }
	// Returns allocated size in bytes
	uint32 GetBytesFree() const { return m_Size - m_Cursor; }
	// Returns allocated size in bytes
	uint32 GetBytesAllocated() const { return m_Cursor; }

private:
	uint8* m_pStorage;
	uint32 m_Size;
	uint32 m_Cursor;
	uint16 m_DefaultAlignment;
	uint16 m_bUserStorage;
};

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FMemoryAllocatorLinear::New(int Alignment)
{
	void* pMem = Alloc(sizeof(T), Alignment);
	return FPlacementNew (pMem) T;
}

// ----------------------------------------------------------------
// Function:	Delete
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FMemoryAllocatorLinear::Delete(T* pObj)
{
	pObj->~T();
}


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
