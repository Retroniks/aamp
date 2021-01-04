// ----------------------------------------------------------------
// File: memorymanager.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <stdlib.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>

#undef new
//#undef malloc
//#undef free

#if defined F_ENABLE_MEMDEBUG

#define F_MEMORY_SAVE_STACKTRACE()	0	// Very slow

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
		uint32			m_Size;				// m_Size of allocation
		uint16			m_Line;				// Line number in filename
		uint16			m_HeadGuard;		// Head guard bytes
		uint8			m_Flags;			// Flags
	};

	const int 		BLOCK_SIZE			= sizeof(SMemoryBlock);
	const int 		GUARD_PATTERN		= 0xBABE;
	const int 		GUARD_SIZE			= 2;

	SMemoryBlock*	g_pFirst			= nullptr;
	SMemoryStats	g_MemoryStats;
	FMutex*g_pMemMutex;
}

//tlsf_pool g_hPool;

#if F_MEMORY_SAVE_STACKTRACE()
// ----------------------------------------------------------------
// Function:	PrintStackTrace
// Description: N/A
// ----------------------------------------------------------------
static void PrintStackTrace(const FStackTrace& StackTrace)
{
	FString Str;
	FSystem::Trace("    Stack Trace:\n");

	for (int i = 0; i < StackTrace.m_nFrames; i++)
	{
		Str.Format("    %i: %s\n", StackTrace.m_nFrames - i - 1, StackTrace.m_pFrames[i].m_Name);
		FSystem::Trace(Str.GetPtr());
	}

	FSystem::Trace("\n");
}
#endif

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
		FLog::Error("Memory overrun detected");
		F_BREAKPOINT;
		return false;
	}

	// Read tail guard as bytes as we can't read unaligned words/halfwords
	uint8* pTailGuard = (uint8*)pBlock + BLOCK_SIZE + pBlock->m_Size;

	if (pTailGuard[0] != (GUARD_PATTERN >> 8) || pTailGuard[1] != (GUARD_PATTERN & 0xFF))
	{
		// Tail guard destroyed
		FLog::Error("Memory overrun detected");
		F_BREAKPOINT;
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	DebugAlloc
// Description: N/A
// ----------------------------------------------------------------
void* DebugAlloc(uint Size, const char* pFile, int Line, bool bArray)
{
	F_ASSERT(Size > 0);

	F_CRITICAL_SECTION_SCOPE(*g_pMemMutex);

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
	FMemory::Fill(pPtr + BLOCK_SIZE, Size, 0xCC);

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
void DebugFree(void* pPtr, bool bArray)
{
	if (pPtr == nullptr)
		return;

	F_CRITICAL_SECTION_SCOPE(*g_pMemMutex);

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

	if (bArray != ((pBlock->m_Flags & MEMFLAG_ARRAY) != 0))
		F_BREAKPOINT; // new/delete [] mismatch

	if (!ValidateBlock(pBlock))
		return;

	g_MemoryStats.m_HeapSize -= pBlock->m_Size;
	g_MemoryStats.m_nAllocations--;

	FMemory::Fill(pPtr, pBlock->m_Size, 0xFE);
	free(pBlock);
	//tlsf_free(g_hPool, pBlock);
}

// ----------------------------------------------------------------
// Function:	new
// Description: N/A
// ----------------------------------------------------------------
void* operator new (size_t Size) F_NEW_DELETE_NOEXCEPT
{
	return DebugAlloc((uint)Size, "N/A", 0, false);
}

// ----------------------------------------------------------------
// Function:	new []
// Description: N/A
// ----------------------------------------------------------------
void* operator new [] (size_t Size) F_NEW_DELETE_NOEXCEPT
{
	return DebugAlloc((uint)Size, "N/A", 0, true);
}

// ----------------------------------------------------------------
// Function:	new
// Description: N/A
// ----------------------------------------------------------------
void* operator new (size_t Size, const char* pFile, int Line) F_NEW_DELETE_NOEXCEPT
{
	return DebugAlloc((uint)Size, pFile, Line, false);
}

// ----------------------------------------------------------------
// Function:	new []
// Description: N/A
// ----------------------------------------------------------------
void* operator new [] (size_t Size, const char* pFile, int Line) F_NEW_DELETE_NOEXCEPT
{
	return DebugAlloc((uint)Size, pFile, Line, true);
}

// ----------------------------------------------------------------
// Function:	delete
// Description: N/A
// ----------------------------------------------------------------
void operator delete (void* pPtr) F_NEW_DELETE_NOEXCEPT
{
	DebugFree(pPtr, false);
}

// ----------------------------------------------------------------
// Function:	delete []
// Description: N/A
// ----------------------------------------------------------------
void operator delete []	(void* pPtr) F_NEW_DELETE_NOEXCEPT
{
	DebugFree(pPtr, true);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void NMemoryManager::Initialize()
{
	g_pMemMutex = FPlacementNew<FMutex>(malloc(sizeof(FMutex)));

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
	g_pMemMutex->~FMutex();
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
	F_CRITICAL_SECTION_SCOPE(*g_pMemMutex);

	const int BufferSize = 1024;
	char Buffer[BufferSize];

	int TotalLeakedBytes = 0;
	SMemoryBlock* pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		FStringTools::Format(Buffer, BufferSize, "  %s(%i): %i bytes leaked\n", pCurrentBlock->m_pFile, pCurrentBlock->m_Line, pCurrentBlock->m_Size);
		FSystem::Trace(Buffer);
#if F_MEMORY_SAVE_STACKTRACE()
		PrintStackTrace(pCurrentBlock->m_StackTrace);
#endif

		TotalLeakedBytes += pCurrentBlock->m_Size;
		pCurrentBlock = pCurrentBlock->m_pNext;
	}

	if (TotalLeakedBytes > 0)
	{
		FStringTools::Format(Buffer, BufferSize, "  Total memory leaked: %i bytes (%i KiB)\n", TotalLeakedBytes, TotalLeakedBytes >> 10);
		FSystem::Trace(Buffer);

		F_BREAKPOINT;
		while (1);
	}

	return TotalLeakedBytes;
}

// ----------------------------------------------------------------
// Function:	ValidateMemory
// Description: N/A
// ----------------------------------------------------------------
bool NMemoryManager::ValidateMemory()
{
	F_CRITICAL_SECTION_SCOPE(*g_pMemMutex);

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

#if !defined F_COMPILER_CL
// ----------------------------------------------------------------
// Function:	new
// Description: Placement new
// ----------------------------------------------------------------
void* operator new (size_t Size, void* pPtr) noexcept
{
	return pPtr;
}
#endif

#define new F_DEBUG_NEW
