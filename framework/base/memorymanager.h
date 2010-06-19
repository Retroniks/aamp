// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: memorymanager.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASEINCLUDE
#error "Included from base.h only"
#endif

#include <new>

#ifdef F_ENABLE_MEMDEBUG
	inline void* operator new		(size_t Size)	{ F_BREAKPOINT; return 0x0; } // !!! Use 'FNew' not 'new' !!!
	inline void* operator new []	(size_t Size)	{ F_BREAKPOINT; return 0x0; } // !!! Use 'FNew' not 'new' !!!

	void* operator new				(size_t Size, const char *pFile, int Line);
	void* operator new []			(size_t Size, const char *pFile, int Line);

	void operator delete			(void *pPtr);
	void operator delete []			(void *pPtr);

	#undef							new
	#undef							delete

	#define FNew					new (__FILE__, __LINE__)
	#define FPlacementNew			new
	#define FDelete					delete

#else

	#define FNew					new
	#define FPlacementNew			new
	#define FDelete					delete

#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemHeap
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMemHeap
{
public:
	FMemHeap(int nMegaBytes);
	~FMemHeap();

	// Allocates a memory chunk
	void* Alloc(int nBytes);
	// Free memory allocated with Alloc
	void Free(void *);
	// Check for corruptions, memory overruns etc
	bool Check();

private:
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemHeap_Incremental
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <int TDefaultAlignment = 2>
class FMemHeap_Incremental
{
public:
	FMemHeap_Incremental(int Size, void* pStorage = 0x0);
	~FMemHeap_Incremental();

	// Allocates n bytes of memory
	void* Alloc(int Size, int Alignment = 0);
	// Invalidates all allocated memory
	void Rewind() { m_Cursor = 0; }
	// Allocates any object
	template <typename T> T* New(int Alignment = 0);

	// Returns allocated size
	int32 GetBytesFree() const { return m_Size - m_Cursor; }
	// Returns allocated size
	int32 GetBytesAllocated() const { return m_Cursor; }
	// Returns total size
	int32 GetTotalSize() const { return m_Size; }

private:
	int8* m_pStorage;
	int32 m_Size;
	int32 m_Cursor;
	bool m_bFreeStorage;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMemHeap_Incremental
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <int TDefaultAlignment>
FMemHeap_Incremental<TDefaultAlignment>::FMemHeap_Incremental(int Size, void* pStorage)
{
	m_Size = Size;
	m_Cursor = 0;
	m_pStorage = pStorage ? (int8*)pStorage : FNew int8 [Size];
	m_bFreeStorage = pStorage == 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FMemHeap_Incremental
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <int TDefaultAlignment>
FMemHeap_Incremental<TDefaultAlignment>::~FMemHeap_Incremental()
{
	if (m_bFreeStorage)
		FDelete [] m_pStorage;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Alloc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <int TDefaultAlignment>
void* FMemHeap_Incremental<TDefaultAlignment>::Alloc(int Size, int Alignment)
{
	if (m_Cursor + Size > m_Size)
	{
		F_BREAKPOINT; // Out-of-memory
		return 0x0;
	}

	void *pMem = m_pStorage + m_Cursor;

	Alignment = FMax(Alignment, TDefaultAlignment);

	m_Cursor += Size;
	m_Cursor = (m_Cursor + (Alignment-1)) & ~(Alignment-1);

	return pMem;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	New
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <int TDefaultAlignment>
template <typename T>
T* FMemHeap_Incremental<TDefaultAlignment>::New(int Alignment)
{
	void* pMem = Alloc(sizeof(T), Alignment);
	return FPlacementNew (pMem) T;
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
	void 			GetMemoryStats(SMemoryStats &rStats);
	int  			DumpAllocations();
	bool			ValidateMemory();
#else
	inline void		Initialize() { }
	inline void		Finalize() { }
	inline void		GetMemoryStats(int &rAllocations, int &rHeapSize) { rAllocations = rHeapSize = 0; }
	inline int	 	DumpAllocations() { return 0; }
	inline bool 	ValidateMemory() { return true; }
#endif
}
