// ----------------------------------------------------------------
// File: allocator_tlsf.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <stdlib.h>
#include <sdk/tlsf/tlsf.h>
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
	if (m_pSystemStorage)
		free(m_pSystemStorage);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorTLSF::Create(size_t Size, void* pStorage, size_t DefaultAlignment)
{
	if (!pStorage)
		pStorage = m_pSystemStorage = malloc(Size);

	m_hPool = tlsf_create_with_pool(pStorage, Size);
	m_DefaultAlignment = DefaultAlignment;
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
	const size_t RealAlign = FMax(Alignment, m_DefaultAlignment);

	void* pBlock;
	if (RealAlign > 4)
		pBlock = tlsf_memalign(m_hPool, RealAlign, Size);
	else
		pBlock = tlsf_malloc(m_hPool, Size); // tlsf_malloc always return 4 byte aligned addresses

	F_ASSERT(((puint)pBlock & (RealAlign - 1)) == 0);

	if (!pBlock)
		F_ERROR_OUTOFMEMORY;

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
