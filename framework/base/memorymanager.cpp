// ----------------------------------------------------------------
// File: memorymanager.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "memorymanager.h"
#include "system.h"
#include "libc.h"

#ifdef ENABLE_MEMORY_MANAGER

#undef new
#undef delete

using namespace NFramework;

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
	int				g_MemMutex;
	int				g_NumberOfAllocations = 0;
}

// ----------------------------------------------------------------
// Name:		AddBlock
// Description: None
// ----------------------------------------------------------------
static void AddBlock(SMemoryBlock *pBlock)
{
	pBlock->pNext = g_pFirst;
	g_pFirst = pBlock;
}

// ----------------------------------------------------------------
// Name:		RemoveBlock
// Description: None
// ----------------------------------------------------------------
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

// ----------------------------------------------------------------
// Name:		ValidateBlock
// Description: Check guard bytes of a memory block
// ----------------------------------------------------------------
static bool ValidateBlock(SMemoryBlock *pBlock)
{
	if (pBlock->HeadGuard != GUARD_PATTERN)
	{
		// Head guard destroyed
		DebugBreak();
		return false;
	}

	// Read tail guard as bytes as we can't read unaligned words/halfwords
	uint8 *pTailGuard = (uint8*)pBlock + BLOCK_SIZE + pBlock->Size; // Tail guard

	if (pTailGuard[0] != (GUARD_PATTERN >> 8) || pTailGuard[1] != (GUARD_PATTERN & 0xFF))
	{
		// Tail guard destroyed
		DebugBreak();
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		DebugAlloc
// Description: None
// ----------------------------------------------------------------
static void* DebugAlloc(uint Size, const char *pFile, int Line)
{
	SCOPE_MUTEX(g_MemMutex);

	int TotalSize = BLOCK_SIZE + Size + GUARD_SIZE;

	uint8 *pPtr = (uint8*)malloc(TotalSize);

	if (pPtr == 0x0)
	{
		DebugOutput("MemoryManager: Out of memory!");
		DebugBreak();
		return 0x0;
	}

	SMemoryBlock *pBlock = (SMemoryBlock*)pPtr;

	pBlock->Size = Size;
	pBlock->Line = Line;
	pBlock->pFile = pFile;

	// Initialize memory
	MemFill(pPtr + BLOCK_SIZE, 0xCC, Size);

	// Initialize guards
	pBlock->HeadGuard = GUARD_PATTERN;

	// Write tail guard as bytes as we can't write unaligned words/halfwords
	uint8 *pTailGuard = pPtr + BLOCK_SIZE + Size;
	pTailGuard[0] = GUARD_PATTERN >> 8;
	pTailGuard[1] = GUARD_PATTERN & 0xFF;

	// Add this block to the list
	AddBlock(pBlock);

	g_NumberOfAllocations++;

	return pPtr + BLOCK_SIZE;
}

// ----------------------------------------------------------------
// Name:		DebugFree
// Description: None
// ----------------------------------------------------------------
static void DebugFree(void *pPtr)
{
	if (pPtr == 0x0)
		return;

	SCOPE_MUTEX(g_MemMutex);

	SMemoryBlock *pBlock = (SMemoryBlock*)((uint8*)pPtr - BLOCK_SIZE);

	if (!RemoveBlock(pBlock))
	{
		// Dual delete or just a bad pointer
		DebugBreak();
		return;
	}

	if (!ValidateBlock(pBlock))
		return;

	MemFill(pPtr, 0xFE, pBlock->Size);
	free(pBlock);
}

// ----------------------------------------------------------------
// Name:		new
// Description: None
// ----------------------------------------------------------------
void *operator new (size_t Size, const char *pFile, int Line)
{
	return DebugAlloc(Size, pFile, Line);
}

// ----------------------------------------------------------------
// Name:		new []
// Description: None
// ----------------------------------------------------------------
void *operator new [] (size_t Size, const char *pFile, int Line)
{
	return DebugAlloc(Size, pFile, Line);
}

// ----------------------------------------------------------------
// Name:		delete
// Description: None
// ----------------------------------------------------------------
void operator delete (void *pPtr)
{
	DebugFree(pPtr);
}

// ----------------------------------------------------------------
// Name:		delete []
// Description: None
// ----------------------------------------------------------------
void operator delete []	(void *pPtr)
{
	DebugFree(pPtr);
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::NMemoryManager::Initialize()
{
	g_MemMutex = NFramework::CreateMutex();
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void NFramework::NMemoryManager::Finalize()
{
	NFramework::DestroyMutex(g_MemMutex);
}

// ----------------------------------------------------------------
// Name:		GetMemoryInfo
// Description: None
// ----------------------------------------------------------------
void NFramework::NMemoryManager::GetMemoryInfo(int &rAllocations, int &rHeapSize)
{
	SCOPE_MUTEX(g_MemMutex);

	rAllocations = 0;
	rHeapSize = 0;

	SMemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		rAllocations++;
		rHeapSize += pCurrentBlock->Size;
		pCurrentBlock = pCurrentBlock->pNext;
	}
}

// ----------------------------------------------------------------
// Name:		DumpMemoryBlocks
// Description: None
// ----------------------------------------------------------------
int NFramework::NMemoryManager::DumpMemoryBlocks()
{
	SCOPE_MUTEX(g_MemMutex);

	const int BufferSize = 1024;
	char Buffer[BufferSize];

	int TotalLeakedBytes = 0;
	SMemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		StringFormat(Buffer, BufferSize, "  %s(%i): %i bytes leaked\n", pCurrentBlock->pFile, pCurrentBlock->Line, pCurrentBlock->Size);
		DebugOutput(Buffer);

		TotalLeakedBytes += pCurrentBlock->Size;	
		pCurrentBlock = pCurrentBlock->pNext;
	}

	if  (TotalLeakedBytes > 0)
	{
		StringFormat(Buffer, BufferSize, "  Total memory leaked: %i bytes (%i KiB)\n", TotalLeakedBytes, TotalLeakedBytes >> 10);
		DebugOutput(Buffer);
	}

	DebugOutput("Memory Manager: Dumping...\n");
	StringFormat(Buffer, BufferSize, "  Total number of allocations: %i\n", g_NumberOfAllocations);
	DebugOutput(Buffer);

	return TotalLeakedBytes;
}

// ----------------------------------------------------------------
// Name:		ValidateMemoryBlocks
// Description: None
// ----------------------------------------------------------------
bool NFramework::NMemoryManager::ValidateMemoryBlocks()
{
	SCOPE_MUTEX(g_MemMutex);

	SMemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		if (!ValidateBlock(pCurrentBlock))
			return false;

		pCurrentBlock = pCurrentBlock->pNext;
	}

	return true;
}

// This needed when batch compiling
#define new new(__FILE__, __LINE__)

#endif
