// ----------------------------------------------------------------
// File: allocator_linear.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "allocator_linear.h"
#include "memory.h"

// ----------------------------------------------------------------
// Function:	FMemoryAllocatorLinear
// Description: N/A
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
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(uint Size, uint DefaultAlignment)
{
	Create(Size, FMemory::AllocAligned(Size, DefaultAlignment), DefaultAlignment);

	m_bUserStorage = false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(uint Size, void* pStorage, uint DefaultAlignment)
{
	F_ASSERT(m_pStorage == nullptr);

	m_Size = Size;
	m_Cursor = 0;
	m_pStorage = (uint8*)pStorage;
	m_bUserStorage = true;
	m_DefaultAlignment = FMax(1u, DefaultAlignment);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorLinear::Alloc(uint Size, uint Alignment)
{
	const puint RealAlign = FMax(Alignment, m_DefaultAlignment) - 1;
	const puint RealSize = Size + RealAlign;
	const puint BaseOffset = m_Cursor.fetch_add((uint32)RealSize);

	if (BaseOffset + RealSize > m_Size)
		F_ERROR_OUTOFMEMORY;

	puint Address = (puint)m_pStorage + BaseOffset;
	Address = (Address + RealAlign) & ~RealAlign;

	return (void*)Address;
}
