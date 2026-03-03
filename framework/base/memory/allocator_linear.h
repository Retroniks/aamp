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
	F_DELETE_COPY_MOVE_ASSIGN(FMemoryAllocatorLinear);

	enum
	{
		DEFAULT_ALIGNMENT = 8
	};

public:
	FMemoryAllocatorLinear();
	~FMemoryAllocatorLinear();

	// Create allocator
	void Create(size_t Size, size_t DefaultAlignment = DEFAULT_ALIGNMENT);
	// Create allocator
	void Create(size_t Size, void* pStorage, size_t DefaultAlignment = DEFAULT_ALIGNMENT);
	// Verify that the heap is not corrupted
	bool CheckHeap() { return true; }

	// Allocates n bytes of memory (THREAD SAFE)
	void* Alloc(size_t Size, size_t Alignment = 0);
	// Free function defined for consistency
	void Free(void*) { }
	// Invalidates all allocated memory
	void Rewind() { m_Cursor = 0; }
	// Allocate object
	template <typename T> T* New(size_t Alignment = 0);
	// Delete object
	template <typename T> void Delete(T* pObj);

	// Returns total size in bytes
	size_t GetSize() const { return m_Size; }
	// Returns allocated size in bytes
	size_t GetBytesFree() const { return m_Size - m_Cursor; }
	// Returns allocated size in bytes
	size_t GetBytesAllocated() const { return m_Cursor; }

private:
	std::atomic<size_t> m_Cursor;
	uint8* m_pStorage;
	size_t m_Size;
	size_t m_DefaultAlignment;
	bool m_bUserStorage;
};

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FMemoryAllocatorLinear::New(size_t Alignment)
{
	void* pMem = Alloc(sizeof(T), FMax(alignof(T), Alignment));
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
