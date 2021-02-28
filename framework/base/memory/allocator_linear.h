// ----------------------------------------------------------------
// File: allocator_linear.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/concurrency/atomic.h>

// ----------------------------------------------------------------
// Class:		FMemoryAllocatorLinear
// Description: N/A
// ----------------------------------------------------------------
class FMemoryAllocatorLinear
{
	F_DISALLOW_COPY_AND_ASSIGN(FMemoryAllocatorLinear);

	enum
	{
		DEFAULT_ALIGNMENT = 8
	};

public:
	FMemoryAllocatorLinear();
	~FMemoryAllocatorLinear();

	// Create allocator
	void Create(uint Size, uint DefaultAlignment = DEFAULT_ALIGNMENT);
	// Create allocator
	void Create(uint Size, void* pStorage, uint DefaultAlignment = DEFAULT_ALIGNMENT);
	// Verify that the heap is not corrupted
	bool CheckHeap() { return true; }

	// Allocates n bytes of memory (THREAD SAFE)
	void* Alloc(uint Size, uint Alignment = 0);
	// Free function defined for consistency
	void Free(void*) { }
	// Invalidates all allocated memory
	void Rewind() { m_Cursor = 0; }
	// Allocate object
	template <typename T> T* New(uint Alignment = 0);
	// Delete object
	template <typename T> void Delete(T* pObj);

	// Returns total size in bytes
	uint32 GetSize() const { return m_Size; }
	// Returns allocated size in bytes
	uint32 GetBytesFree() const { return m_Size - m_Cursor; }
	// Returns allocated size in bytes
	uint32 GetBytesAllocated() const { return m_Cursor; }

private:
	atomic<uint32> m_Cursor;
	uint8* m_pStorage;
	uint32 m_Size;
	uint16 m_DefaultAlignment;
	uint16 m_bUserStorage;
};

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FMemoryAllocatorLinear::New(uint Alignment)
{
	void* pMem = Alloc(sizeof(T), Alignment);
	return FPlacementNew<T>(pMem);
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
