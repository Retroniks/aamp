// ----------------------------------------------------------------
// File: allocator_tlsf.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
class F_ALIGN(16) FMemoryAllocatorTLSF
{
	F_DISALLOW_COPY_AND_ASSIGN(FMemoryAllocatorTLSF);

	enum
	{
		DEFAULT_ALIGNMENT = 4
	};

public:
	FMemoryAllocatorTLSF();
	~FMemoryAllocatorTLSF();

	// Create allocator
	void Create(int Size, void* pStorage = nullptr, int DefaultAlignment = DEFAULT_ALIGNMENT);
	// Verify that the heap is not corrupted
	bool CheckHeap();

	// Allocates n bytes of memory
	void* Alloc(int Size, int Alignment = 0);
	// Free memory
	void Free(void*);
	// Allocate object
	template <typename T> T* New(int Alignment = 0);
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
T* FMemoryAllocatorTLSF::New(int Alignment)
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
