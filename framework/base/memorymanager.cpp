// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: memorymanager.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <cstdlib>
//#include <sdk/tlsf/tlsf.h>
#include "system.h"
#include "libc.h"
#include "base.h"

#ifdef F_ENABLE_MEMDEBUG

using namespace NFramework;
using namespace NMemoryManager;

namespace
{
	// ____________________________________________________
	// |                    |                |            |
	// | MemoryBlock struct | Allocated data | Tail guard |
	// |                    |                |            |
	// ----------------------------------------------------
	struct SMemoryBlock
	{
		const char*		pFile;			// Filename in which the allocation was invoked
		SMemoryBlock*	pNext;			// Pointer to next memory block
		uint32			Size;			// Size of allocation
		uint16			Line;			// Line number in filename
		uint16			HeadGuard;		// Head guard bytes
	};

	const int 		BLOCK_SIZE			= sizeof(SMemoryBlock);
	const int 		GUARD_PATTERN		= 0xBABE;
	const int 		GUARD_SIZE			= 2;

	SMemoryBlock*	g_pFirst			= 0x0;
	SMemoryStats	g_MemoryStats;
	MutexT			g_MemMutex;
}

tlsf_pool g_hPool;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddBlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void AddBlock(SMemoryBlock *pBlock)
{
	pBlock->pNext = g_pFirst;
	g_pFirst = pBlock;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveBlock
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static bool RemoveBlock(SMemoryBlock *pBlock)
{
	SMemoryBlock *pPrevBlock = 0x0;
	SMemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		if (pCurrentBlock == pBlock)
		{
			if (pPrevBlock == 0x0)
				g_pFirst = pBlock->pNext;
			else
				pPrevBlock->pNext = pBlock->pNext;

			return true;
		}

		pPrevBlock = pCurrentBlock;
		pCurrentBlock = pCurrentBlock->pNext;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ValidateBlock
// Description: Check guard bytes of a memory block
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static bool ValidateBlock(SMemoryBlock *pBlock)
{
	if (pBlock->HeadGuard != GUARD_PATTERN)
	{
		// Head guard destroyed
		F_TRACEALWAYS("MEMORY OVERRUN DETECTED. HALTING!\n");
		F_BREAKPOINT;
		return false;
	}

	// Read tail guard as bytes as we can't read unaligned words/halfwords
	uint8 *pTailGuard = (uint8*)pBlock + BLOCK_SIZE + pBlock->Size;

	if (pTailGuard[0] != (GUARD_PATTERN >> 8) || pTailGuard[1] != (GUARD_PATTERN & 0xFF))
	{
		// Tail guard destroyed
		F_TRACEALWAYS("MEMORY OVERRUN DETECTED. HALTING!\n");
		F_BREAKPOINT;
		return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DebugAlloc
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void* DebugAlloc(uint Size, const char *pFile, int Line)
{
	F_LOCK(g_MemMutex);

	int TotalSize = BLOCK_SIZE + Size + GUARD_SIZE;

	//uint8 *pPtr = (uint8*)malloc(TotalSize);
	uint8 *pPtr = (uint8*)tlsf_malloc(g_hPool, TotalSize);

	if (pPtr == 0x0)
	{
		F_TRACEALWAYS("OUT OF MEMORY. HALTING!\n");
		F_BREAKPOINT;
		return 0x0;
	}

	SMemoryBlock *pBlock = (SMemoryBlock*)pPtr;

	pBlock->Size = Size;
	pBlock->Line = Line;
	pBlock->pFile = pFile;

	// Initialize memory
	MemFill(pPtr + BLOCK_SIZE, Size, 0xCC);

	// Initialize guards
	pBlock->HeadGuard = GUARD_PATTERN;

	// Write tail guard as bytes as we can't write unaligned words/halfwords
	uint8 *pTailGuard = pPtr + BLOCK_SIZE + Size;
	pTailGuard[0] = GUARD_PATTERN >> 8;
	pTailGuard[1] = GUARD_PATTERN & 0xFF;

	// Add this block to the list
	AddBlock(pBlock);

	g_MemoryStats.m_HeapSize += Size;
	g_MemoryStats.m_NumAllocations++;

	return pPtr + BLOCK_SIZE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DebugFree
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void DebugFree(void *pPtr)
{
	if (pPtr == 0x0)
		return;

	F_LOCK(g_MemMutex);

	SMemoryBlock *pBlock = (SMemoryBlock*)((uint8*)pPtr - BLOCK_SIZE);

	if (!RemoveBlock(pBlock))
	{
		// Dual delete or just a bad pointer
		F_BREAKPOINT;
		return;
	}

	if (!ValidateBlock(pBlock))
		return;

	g_MemoryStats.m_HeapSize -= pBlock->Size;
	g_MemoryStats.m_NumAllocations--;

	MemFill(pPtr, pBlock->Size, 0xFE);
	tlsf_free(g_hPool, pBlock);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	new
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void *operator new (size_t Size, const char *pFile, int Line)
{
	return DebugAlloc(Size, pFile, Line);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	new []
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void *operator new [] (size_t Size, const char *pFile, int Line)
{
	return DebugAlloc(Size, pFile, Line);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	delete
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void operator delete (void *pPtr)
{
	DebugFree(pPtr);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	delete []
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void operator delete []	(void *pPtr)
{
	DebugFree(pPtr);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NMemoryManager::Initialize()
{
	g_MemMutex = NFramework::Sys_MutexCreate();

	int nBytes = 40*1024*1024;
	void *pMem = malloc(nBytes);
	g_hPool = tlsf_create(pMem, nBytes);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Finalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NMemoryManager::Finalize()
{
	NFramework::Sys_MutexDestroy(g_MemMutex);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMemoryStats
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NMemoryManager::GetMemoryStats(SMemoryStats &rStats)
{
	rStats = g_MemoryStats;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DumpAllocations
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NMemoryManager::DumpAllocations()
{
	F_LOCK(g_MemMutex);

	const int BufferSize = 1024;
	char Buffer[BufferSize];

	int TotalLeakedBytes = 0;
	SMemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		StringFormat(Buffer, BufferSize, "  %s(%i): %i bytes leaked\n", pCurrentBlock->pFile, pCurrentBlock->Line, pCurrentBlock->Size);
		Sys_TraceMsg(Buffer);

		TotalLeakedBytes += pCurrentBlock->Size;	
		pCurrentBlock = pCurrentBlock->pNext;
	}

	if  (TotalLeakedBytes > 0)
	{
		StringFormat(Buffer, BufferSize, "  Total memory leaked: %i bytes (%i KiB)\n", TotalLeakedBytes, TotalLeakedBytes >> 10);
		Sys_TraceMsg(Buffer);
	}

	return TotalLeakedBytes;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ValidateMemory
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::NMemoryManager::ValidateMemory()
{
	F_SCOPE(NMemoryManager::ValidateMemory);
	F_LOCK(g_MemMutex);

	SMemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		if (!ValidateBlock(pCurrentBlock))
			return false;

		pCurrentBlock = pCurrentBlock->pNext;
	}

	return true;
}

#endif
