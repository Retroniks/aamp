// ----------------------------------------------------------------
// File: allocator_linear.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "allocator_linear.h"
#include "memory.h"

// ----------------------------------------------------------------
// Function:	FMemoryAllocatorLinear
// Description:	N/A
// ----------------------------------------------------------------
FMemoryAllocatorLinear::FMemoryAllocatorLinear()
{
	m_Size = 0;
	m_Cursor = 0;
	m_pStorage = nullptr;
	m_bUserStorage = false;
	m_DefaultAlignment = DEFAULT_ALIGNMENT;
}

// ----------------------------------------------------------------
// Function:	~FMemoryAllocatorLinear
// Description:	N/A
// ----------------------------------------------------------------
FMemoryAllocatorLinear::~FMemoryAllocatorLinear()
{
	if (!m_bUserStorage)
	{
		FMemory::FreeAligned(m_pStorage);
		m_pStorage = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(size_t Size, size_t DefaultAlignment)
{
	Create(Size, FMemory::AllocAligned(Size, DefaultAlignment), DefaultAlignment);

	m_bUserStorage = false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(size_t Size, void* pStorage, size_t DefaultAlignment)
{
	F_ASSERT(m_pStorage == nullptr);

	m_Size = Size;
	m_Cursor = 0;
	m_pStorage = (uint8*)pStorage;
	m_bUserStorage = true;
	m_DefaultAlignment = FMax(size_t(1), DefaultAlignment);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description:	N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorLinear::Alloc(size_t Size, size_t Alignment)
{
	const size_t RealAlign = FMax(Alignment, m_DefaultAlignment) - 1;
	const size_t RealSize = Size + RealAlign;
	const size_t BaseOffset = m_Cursor.fetch_add(RealSize);

	if (BaseOffset + RealSize > m_Size)
		F_ERROR_OUTOFMEMORY;

	puint Address = (puint)m_pStorage + BaseOffset;
	Address = (Address + RealAlign) & ~RealAlign;

	return (void*)Address;
}
