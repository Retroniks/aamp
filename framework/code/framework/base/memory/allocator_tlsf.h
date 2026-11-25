// ----------------------------------------------------------------
// File: allocator_tlsf.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FMemoryAllocatorTLSF
// Description:	N/A
// ----------------------------------------------------------------
class FMemoryAllocatorTLSF
{
	F_DELETE_COPY_MOVE_ASSIGN(FMemoryAllocatorTLSF);

	enum
	{
		DEFAULT_ALIGNMENT = 16
	};

public:
	FMemoryAllocatorTLSF();
	~FMemoryAllocatorTLSF();

	// Create allocator
	bool Create(size_t Size, void* pStorage = nullptr, size_t DefaultAlignment = DEFAULT_ALIGNMENT);
	// Destroy allocator
	void Destroy();
	// Verify that the heap is not corrupted
	bool CheckHeap();

	// Allocates n bytes of memory and asserts on OOM
	void* Alloc(size_t Size, size_t Alignment = 0);
	// Allocates n bytes of memory and returns null on OOM without asserting
	void* TryAlloc(size_t Size, size_t Alignment = 0);
	// Free memory
	void Free(void*);
	// Allocate object
	template <typename T> T* New(size_t Alignment = 0);
	// Delete object
	template <typename T> void Delete(T* pObj);

private:
	void* m_hPool;
	void* m_pSystemStorage;
	size_t m_DefaultAlignment;
};

// ----------------------------------------------------------------
// Function:	New
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
T* FMemoryAllocatorTLSF::New(size_t Alignment)
{
	void* pMem = Alloc(sizeof(T), FMax(alignof(T), Alignment));
	return FPlacementNew<T>(pMem);
}

// ----------------------------------------------------------------
// Function:	Delete
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FMemoryAllocatorTLSF::Delete(T* pObj)
{
	pObj->~T();
	Free(pObj);
}
