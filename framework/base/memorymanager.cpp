// ----------------------------------------------------------------
// File: memorymanager.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdlib>
#include <framework/base/sys/sys.h>
#include <framework/base/sys/mutex.h>
#include <sdk/tlsf/tlsf.h>
#include "libc.h"
#include "base.h"

#define F_MEMORY_SAVE_STACKTRACE()	0	// Very slow

// ----------------------------------------------------------------
// Function:	FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
FMemoryAllocatorTLSF::FMemoryAllocatorTLSF()
{
	m_hPool = nullptr;
	m_pSystemStorage = nullptr;
	m_DefaultAlignment = F_MEMHEAP_DEFAULT_ALIGN;
}

// ----------------------------------------------------------------
// Function:	~FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
FMemoryAllocatorTLSF::~FMemoryAllocatorTLSF()
{
	if (m_pSystemStorage)
		free(m_pSystemStorage);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorTLSF::Create(int Size, void* pStorage, int DefaultAlignment)
{
	if (!pStorage)
		pStorage = m_pSystemStorage = malloc(Size);

	m_hPool = tlsf_create(pStorage, Size);
	m_DefaultAlignment = DefaultAlignment;
}

// ----------------------------------------------------------------
// Function:	CheckHeap
// Description: N/A
// ----------------------------------------------------------------
bool FMemoryAllocatorTLSF::CheckHeap()
{
	return !tlsf_check_heap(m_hPool);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorTLSF::Alloc(int Size, int Alignment)
{
	void* pBlock;

	int RealAlign = FMax(Alignment, m_DefaultAlignment);
	if (RealAlign > 4)
		pBlock = tlsf_memalign(m_hPool, RealAlign, Size);
	else
		pBlock = tlsf_malloc(m_hPool, Size); // tlsf_malloc always return 4 byte aligned addresses

	F_ASSERT(((puint)pBlock & (RealAlign - 1)) == 0);

	if (!pBlock)
		F_ERROR_OUTOFMEMORY;

	return pBlock;
}

// ----------------------------------------------------------------
// Function:	Free
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorTLSF::Free(void* pMem)
{
	tlsf_free(m_hPool, pMem);
}



// ----------------------------------------------------------------
// Function:	FMemoryAllocatorLinear
// Description: N/A
// ----------------------------------------------------------------
FMemoryAllocatorLinear::FMemoryAllocatorLinear()
{
	m_Size = 0;
	m_Cursor = 0;
	m_pStorage = nullptr;
	m_bUserStorage = false;
	m_DefaultAlignment = F_MEMHEAP_DEFAULT_ALIGN;
}

// ----------------------------------------------------------------
// Function:	~FMemoryAllocatorLinear
// Description: N/A
// ----------------------------------------------------------------
FMemoryAllocatorLinear::~FMemoryAllocatorLinear()
{
	if (!m_bUserStorage)
		F_SAFEARRAYDELETE(m_pStorage);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(int Size, int DefaultAlignment)
{
	Create(Size, FNew uint8 [Size], DefaultAlignment);

	m_bUserStorage = false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(int Size, void* pStorage, int DefaultAlignment)
{
	F_ASSERT(m_pStorage == nullptr);

	m_Size = Size;
	m_Cursor = 0;
	m_pStorage = (uint8*)pStorage;
	m_bUserStorage = true;
	m_DefaultAlignment = FMax(1, DefaultAlignment);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorLinear::Alloc(int Size, int Alignment)
{
	uint32 RealAlign = FMax(Alignment, m_DefaultAlignment) - 1;
	uint32 RealSize = Size + RealAlign;
	uint32 BaseOffset = FAtomicAdd(m_Cursor, RealSize);

	if (BaseOffset + RealSize > m_Size)
		F_ERROR_OUTOFMEMORY;

	puint Address = (puint)m_pStorage + (puint)BaseOffset;
	Address = (Address + RealAlign) & ~RealAlign;

	return (void*)Address;
}


#ifdef F_ENABLE_MEMDEBUG

using namespace NMemoryManager;

namespace
{
	enum
	{
		MEMFLAG_ARRAY = F_BIT(0),
	};

	// ____________________________________________________
	// |                    |                |            |
	// | MemoryBlock struct | Allocated data | Tail guard |
	// |                    |                |            |
	// ----------------------------------------------------
	struct SMemoryBlock
	{
#if F_MEMORY_SAVE_STACKTRACE()
		FStackTrace		m_StackTrace;		// Stack trace for this allocation
#endif
		const char*		m_pFile;			// Filename in which the allocation was invoked
		SMemoryBlock*	m_pNext;			// Pointer to next memory block
		uint32			m_Size	: 24;		// m_Size of allocation
		uint32			m_Flags : 8;		// Flags
		uint16			m_Line;				// Line number in filename
		uint16			m_HeadGuard;		// Head guard bytes
	};

	const int 		BLOCK_SIZE			= sizeof SMemoryBlock;
	const int 		GUARD_PATTERN		= 0xBABE;
	const int 		GUARD_SIZE			= 2;

	SMemoryBlock*	g_pFirst			= nullptr;
	SMemoryStats	g_MemoryStats;
	FMutexReentrant*g_pMemMutex;
}

//tlsf_pool g_hPool;

// ----------------------------------------------------------------
// Function:	PrintStackTrace
// Description: N/A
// ----------------------------------------------------------------
static void PrintStackTrace(const FStackTrace& StackTrace)
{
	FTraceMessage("    Stack Trace:\n");

	for (int i = 0; i < StackTrace.m_nFrames; i++)
		FTraceMessage("    %i: %s\n", StackTrace.m_nFrames - i - 1, StackTrace.m_pFrames[i].m_Name);

	FTraceMessage("\n");
}

// ----------------------------------------------------------------
// Function:	AddBlock
// Description: N/A
// ----------------------------------------------------------------
static void AddBlock(SMemoryBlock* pBlock)
{
	pBlock->m_pNext = g_pFirst;
	g_pFirst = pBlock;
}

// ----------------------------------------------------------------
// Function:	RemoveBlock
// Description: N/A
// ----------------------------------------------------------------
static bool RemoveBlock(SMemoryBlock* pBlock)
{
	SMemoryBlock* pPrevBlock = nullptr;
	SMemoryBlock* pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		if (pCurrentBlock == pBlock)
		{
			if (pPrevBlock == nullptr)
				g_pFirst = pBlock->m_pNext;
			else
				pPrevBlock->m_pNext = pBlock->m_pNext;

			return true;
		}

		pPrevBlock = pCurrentBlock;
		pCurrentBlock = pCurrentBlock->m_pNext;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	ValidateBlock
// Description: Check guard bytes of a memory block
// ----------------------------------------------------------------
static bool ValidateBlock(SMemoryBlock* pBlock)
{
	if (pBlock->m_HeadGuard != GUARD_PATTERN)
	{
		// Head guard destroyed
		FTraceMessage("HALT: Memory overrun detected\n");
		F_BREAKPOINT;
		return false;
	}

	// Read tail guard as bytes as we can't read unaligned words/halfwords
	uint8* pTailGuard = (uint8*)pBlock + BLOCK_SIZE + pBlock->m_Size;

	if (pTailGuard[0] != (GUARD_PATTERN >> 8) || pTailGuard[1] != (GUARD_PATTERN & 0xFF))
	{
		// Tail guard destroyed
		FTraceMessage("HALT: Memory overrun detected\n");
		F_BREAKPOINT;
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	DebugAlloc
// Description: N/A
// ----------------------------------------------------------------
static void* DebugAlloc(uint Size, const char* pFile, int Line, bool bArray)
{
	F_ASSERT(Size > 0);

	F_SCOPE_LOCK_MUTEX(g_pMemMutex);

	int TotalSize = BLOCK_SIZE + Size + GUARD_SIZE;

	uint8* pPtr = (uint8*)malloc(TotalSize);
	//uint8 *pPtr = (uint8*)tlsf_malloc(g_hPool, TotalSize);

	if (pPtr == nullptr)
	{
		F_ERROR_OUTOFMEMORY;
		return nullptr;
	}

	SMemoryBlock* pBlock = (SMemoryBlock*)pPtr;

	pBlock->m_Size = Size;
	pBlock->m_Line = Line;
	pBlock->m_Flags = bArray ? MEMFLAG_ARRAY : 0;
	pBlock->m_pFile = pFile;
#if F_MEMORY_SAVE_STACKTRACE()
	pBlock->m_StackTrace = FSystem::StackTraceCapture();
#endif

	// Initialize memory
	FMemFill(pPtr + BLOCK_SIZE, Size, 0xCC);

	// Initialize guards
	pBlock->m_HeadGuard = GUARD_PATTERN;

	// Write tail guard as bytes as we can't write unaligned words/halfwords
	uint8* pTailGuard = pPtr + BLOCK_SIZE + Size;
	pTailGuard[0] = GUARD_PATTERN >> 8;
	pTailGuard[1] = GUARD_PATTERN & 0xFF;

	// Add this block to the list
	AddBlock(pBlock);

	g_MemoryStats.m_HeapSize += Size;
	g_MemoryStats.m_nAllocations++;

	return pPtr + BLOCK_SIZE;
}

// ----------------------------------------------------------------
// Function:	DebugFree
// Description: N/A
// ----------------------------------------------------------------
static void DebugFree(void* pPtr, bool bArray)
{
	if (pPtr == nullptr)
		return;

	F_SCOPE_LOCK_MUTEX(g_pMemMutex);

	SMemoryBlock* pBlock = (SMemoryBlock*)((uint8*)pPtr - BLOCK_SIZE);

#if F_MEMORY_SAVE_STACKTRACE()
	// Free stack trace
	FSystem::StackTraceFree(pBlock->m_StackTrace);
#endif

	// Remove block from linked list
	if (!RemoveBlock(pBlock))
	{
		// Dual delete or just a bad pointer
		F_BREAKPOINT;
		return;
	}

	if (bArray != (pBlock->m_Flags&MEMFLAG_ARRAY)!=0)
		F_BREAKPOINT; // new/delete [] mismatch

	if (!ValidateBlock(pBlock))
		return;

	g_MemoryStats.m_HeapSize -= pBlock->m_Size;
	g_MemoryStats.m_nAllocations--;

	FMemFill(pPtr, pBlock->m_Size, 0xFE);
	free(pBlock);
	//tlsf_free(g_hPool, pBlock);
}

// ----------------------------------------------------------------
// Function:	new
// Description: N/A
// ----------------------------------------------------------------
void* operator new (size_t Size, const char* pFile, int Line)
{
	return DebugAlloc(Size, pFile, Line, false);
}

// ----------------------------------------------------------------
// Function:	new []
// Description: N/A
// ----------------------------------------------------------------
void* operator new [] (size_t Size, const char* pFile, int Line)
{
	return DebugAlloc(Size, pFile, Line, true);
}

// ----------------------------------------------------------------
// Function:	delete
// Description: N/A
// ----------------------------------------------------------------
void operator delete (void* pPtr)
{
	DebugFree(pPtr, false);
}

// ----------------------------------------------------------------
// Function:	delete []
// Description: N/A
// ----------------------------------------------------------------
void operator delete []	(void* pPtr)
{
	DebugFree(pPtr, true);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void NMemoryManager::Initialize()
{
	g_pMemMutex = FPlacementNew (malloc(sizeof FMutexReentrant)) FMutexReentrant;

//	int nBytes = 40*1024*1024;
//	void *pBlock = malloc(nBytes);
//	g_hPool = tlsf_create(pBlock, nBytes);
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description: N/A
// ----------------------------------------------------------------
void NMemoryManager::Finalize()
{
	g_pMemMutex->~FMutexReentrant();
	free(g_pMemMutex);
	g_pMemMutex = nullptr;
}

// ----------------------------------------------------------------
// Function:	GetMemoryStats
// Description: N/A
// ----------------------------------------------------------------
void NMemoryManager::GetMemoryStats(SMemoryStats& rStats)
{
	rStats = g_MemoryStats;
}

// ----------------------------------------------------------------
// Function:	DumpAllocations
// Description: N/A
// ----------------------------------------------------------------
int NMemoryManager::DumpAllocations()
{
	F_SCOPE_LOCK_MUTEX(g_pMemMutex);

	const int BufferSize = 1024;
	char Buffer[BufferSize];

	int TotalLeakedBytes = 0;
	SMemoryBlock* pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		FStringTools::Format(Buffer, BufferSize, "  %s(%i): %i bytes leaked\n", pCurrentBlock->m_pFile, pCurrentBlock->m_Line, pCurrentBlock->m_Size);
		FTraceMessage(Buffer);
#if F_MEMORY_SAVE_STACKTRACE()
		PrintStackTrace(pCurrentBlock->m_StackTrace);
#endif

		TotalLeakedBytes += pCurrentBlock->m_Size;
		pCurrentBlock = pCurrentBlock->m_pNext;
	}

	if  (TotalLeakedBytes > 0)
	{
		FStringTools::Format(Buffer, BufferSize, "  Total memory leaked: %i bytes (%i KiB)\n", TotalLeakedBytes, TotalLeakedBytes >> 10);
		FTraceMessage(Buffer);
	}

	return TotalLeakedBytes;
}

// ----------------------------------------------------------------
// Function:	ValidateMemory
// Description: N/A
// ----------------------------------------------------------------
bool NMemoryManager::ValidateMemory()
{
	F_SCOPE_LOCK_MUTEX(g_pMemMutex);

	SMemoryBlock* pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		if (!ValidateBlock(pCurrentBlock))
			return false;

		pCurrentBlock = pCurrentBlock->m_pNext;
	}

	return true;
}

#endif
