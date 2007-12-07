// ----------------------------------------------------------------
// File: memorymanager.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdlib>
#include "memorymanager.h"
#include "libc.h"
#include "log.h"

#ifdef CONF_DEBUG

#undef new

using namespace NFramework;

// ____________________________________________________
// |                    |                |            |
// | MemoryBlock struct | Allocated data | Tail guard |
// |                    |                |            |
// ----------------------------------------------------

namespace
{
	struct MemoryBlock
	{
		const char*		pFile;			// Filename in which the allocation was invoked
		MemoryBlock*	pNext;			// Pointer to next memory block
		uint32			Size;			// Size of allocation
		uint16			Line;			// Line number in filename
		uint16			HeadGuard;		// Head guard bytes
	};

	const int BLOCK_SIZE				= sizeof(MemoryBlock);
	const int GUARD_PATTERN				= 0xBABE;
	const int GUARD_SIZE				= 2;

	MemoryBlock* g_pFirst				= 0x0;
	int32 g_HeapSize					= 0;
}

// ----------------------------------------------------------------
// Name:		GetNumBlocks
// Description: None
// ----------------------------------------------------------------
int NFramework::NMemoryManager::GetNumBlocks()
{
	int n = 0;

	MemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		n++;
		pCurrentBlock = pCurrentBlock->pNext;
	}

	return n;
}

// ----------------------------------------------------------------
// Name:		GetHeapSize
// Description: None
// ----------------------------------------------------------------
int NFramework::NMemoryManager::GetHeapSize()
{
	return g_HeapSize;
}

// ----------------------------------------------------------------
// Name:		AddBlock
// Description: None
// ----------------------------------------------------------------
static void AddBlock(MemoryBlock *pBlock)
{
	pBlock->pNext = g_pFirst;
	g_pFirst = pBlock;
}

// ----------------------------------------------------------------
// Name:		RemoveBlock
// Description: None
// ----------------------------------------------------------------
static bool RemoveBlock(MemoryBlock *pBlock)
{
	MemoryBlock *pPrevBlock = 0x0;
	MemoryBlock *pCurrentBlock = g_pFirst;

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
static bool ValidateBlock(MemoryBlock *pBlock)
{
	if (pBlock->HeadGuard != GUARD_PATTERN)
	{
		CLog::Write("MMGR: Heap underrun detected!\n");
		CLog::Write("MMGR: in '%s' : (%i)\n", pBlock->pFile, pBlock->Line);
		return false;
	}

	// Read tail guard as bytes as we can read unaligned words/halfwords
	uint8 *pTailGuard = (uint8*)pBlock + BLOCK_SIZE + pBlock->Size; // Tail guard

	if (pTailGuard[0] != (GUARD_PATTERN >> 8) || pTailGuard[1] != (GUARD_PATTERN & 0xFF))
	{

		CLog::Write("MMGR: Heap overrun detected!\n");
		CLog::Write("MMGR: in '%s' : (%i)\n", pBlock->pFile, pBlock->Line);
//		CLog::Write("MMGR: Guard is '%X'\n", TailGuard);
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
	int TotalSize = BLOCK_SIZE + Size + GUARD_SIZE;

	uint8 *pPtr = (uint8*)malloc(TotalSize);

	if (uint32(pPtr) & 1)
		CLog::Write("MMGR: Unaligned pointer!");

	if (pPtr == 0x0)
	{
		CLog::Write("MMGR: Out of memory!");
		return 0x0;
	}

	MemoryBlock *pBlock = (MemoryBlock*)pPtr;

	pBlock->Size = Size;
	pBlock->Line = Line;
	pBlock->pFile = pFile;

	// Initialize memory
	MemFill(pPtr + BLOCK_SIZE, 0xCC, Size);

	// Initialize guards
	pBlock->HeadGuard = GUARD_PATTERN; // Head guard

	// Write tail guard as bytes as we can write unaligned words/halfwords
	uint8 *pTailGuard = pPtr + BLOCK_SIZE + Size; // Tail guard
	pTailGuard[0] = GUARD_PATTERN >> 8;
	pTailGuard[1] = GUARD_PATTERN & 0xFF;

	// Add this block to the list
	AddBlock(pBlock);
	g_HeapSize += Size;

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

	MemoryBlock *pBlock = (MemoryBlock*)((uint8*)pBlockPtr - BLOCK_SIZE);

	MemFill(pPtr, 0xFE, pBlock->Size);

	if (!RemoveBlock(pBlock))
	{
		CLog::Write("MMGR: RemoveBlock() failed!\n");
		return;
	}

	ValidateBlock(pBlock);

	g_HeapSize -= pBlock->Size;

	if (g_HeapSize < 0)
		CLog::Write("MMGR: Heap corruption detected. Heap size < 0!\n");
	else
		free(pPtr);
}

// ----------------------------------------------------------------
// Name:		DumpBlocks
// Description: None
// ----------------------------------------------------------------
void NFramework::NMemoryManager::DumpBlocks()
{
	MemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		CLog::Write("%s(%i): %i b\n", pCurrentBlock->pFile, pCurrentBlock->Line, pCurrentBlock->Size);
		pCurrentBlock = pCurrentBlock->pNext;
	}
}

// ----------------------------------------------------------------
// Name:		ValidateBlocks
// Description: None
// ----------------------------------------------------------------
bool NFramework::NMemoryManager::ValidateBlocks()
{
	MemoryBlock *pCurrentBlock = g_pFirst;

	while (pCurrentBlock)
	{
		if (!ValidateBlock(pCurrentBlock))
			return false;

		pCurrentBlock = pCurrentBlock->pNext;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		new
// Description: None
// ----------------------------------------------------------------
void *operator new (uint Size, const char *pFile, int Line) throw()
{
	return DebugAlloc(Size, pFile, Line);
}

// ----------------------------------------------------------------
// Name:		new []
// Description: None
// ----------------------------------------------------------------
void *operator new [] (uint Size, const char *pFile, int Line) throw()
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

#endif
