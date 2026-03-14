// ----------------------------------------------------------------
// File: allocator_tlsf.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <sdk/tlsf/tlsf.h>
#include <framework/base/memory/memory.h>
#include "allocator_tlsf.h"

// ----------------------------------------------------------------
// Function:	FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
FMemoryAllocatorTLSF::FMemoryAllocatorTLSF()
{
	m_hPool = nullptr;
	m_pSystemStorage = nullptr;
	m_DefaultAlignment = DEFAULT_ALIGNMENT;
}

// ----------------------------------------------------------------
// Function:	~FMemoryAllocatorTLSF
// Description: N/A
// ----------------------------------------------------------------
FMemoryAllocatorTLSF::~FMemoryAllocatorTLSF()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FMemoryAllocatorTLSF::Create(size_t Size, void* pStorage, size_t DefaultAlignment)
{
	if (pStorage == nullptr)
		pStorage = m_pSystemStorage = FMemory::AllocAligned(Size, DefaultAlignment);

	m_hPool = tlsf_create_with_pool(pStorage, Size);
	m_DefaultAlignment = DefaultAlignment;

	return m_hPool != nullptr;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorTLSF::Destroy()
{
	if (m_hPool)
	{
		tlsf_destroy(m_hPool);
		m_hPool = nullptr;
	}

	if (m_pSystemStorage)
	{
		FMemory::FreeAligned(m_pSystemStorage);
		m_pSystemStorage = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	CheckHeap
// Description: N/A
// ----------------------------------------------------------------
bool FMemoryAllocatorTLSF::CheckHeap()
{
	return !tlsf_check(m_hPool);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorTLSF::Alloc(size_t Size, size_t Alignment)
{
	void* pBlock = TryAlloc(Size, Alignment);
	if (pBlock == nullptr)
		F_ERROR_OUTOFMEMORY;

	return pBlock;
}

// ----------------------------------------------------------------
// Function:	TryAlloc
// Description: N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorTLSF::TryAlloc(size_t Size, size_t Alignment)
{
	const size_t RealAlign = FMax(Alignment, m_DefaultAlignment);

	void* pBlock;
	if (RealAlign > 4)
		pBlock = tlsf_memalign(m_hPool, RealAlign, Size);
	else
		pBlock = tlsf_malloc(m_hPool, Size); // tlsf_malloc always return 4 byte aligned addresses

	F_ASSERT(((puint)pBlock & (RealAlign - 1)) == 0 || !pBlock);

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
