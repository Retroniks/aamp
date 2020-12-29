// ----------------------------------------------------------------
// File: allocator_tlsf.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
class FMemoryAllocatorTLSF
{
	F_DISALLOW_COPY_AND_ASSIGN(FMemoryAllocatorTLSF);

	enum
	{
		DEFAULT_ALIGNMENT = 8
	};

public:
	FMemoryAllocatorTLSF();
	~FMemoryAllocatorTLSF();

	// Create allocator
	void Create(uint Size, void* pStorage = nullptr, uint DefaultAlignment = DEFAULT_ALIGNMENT);
	// Verify that the heap is not corrupted
	bool CheckHeap();

	// Allocates n bytes of memory
	void* Alloc(uint Size, uint Alignment = 0);
	// Free memory
	void Free(void*);
	// Allocate object
	template <typename T> T* New(uint Alignment = 0);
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
T* FMemoryAllocatorTLSF::New(uint Alignment)
{
	void* pMem = Alloc(sizeof(T), Alignment);
	return FPlacementNew<T>(pMem);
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
