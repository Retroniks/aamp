// ----------------------------------------------------------------
// File: allocator_linear.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "allocator_linear.h"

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
		F_SAFEARRAYDELETE(m_pStorage);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(int Size, int DefaultAlignment)
{
	Create(Size, new uint8 [Size], DefaultAlignment);

	m_bUserStorage = false;
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FMemoryAllocatorLinear::Create(int Size, void* pStorage, int DefaultAlignment)
{
	F_ASSERT(m_pStorage == nullptr);

	m_Size = Size;
	m_Cursor = 0;
	m_pStorage = (uint8*)pStorage;
	m_bUserStorage = true;
	m_DefaultAlignment = FMax(1, DefaultAlignment);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
void* FMemoryAllocatorLinear::Alloc(int Size, int Alignment)
{
	const uint32 RealAlign = FMax(Alignment, m_DefaultAlignment) - 1;
	const uint32 RealSize = Size + RealAlign;
	const uint32 BaseOffset = m_Cursor.LoadAdd(RealSize);

	if (BaseOffset + RealSize > m_Size)
		F_ERROR_OUTOFMEMORY;

	puint Address = (puint)m_pStorage + (puint)BaseOffset;
	Address = (Address + RealAlign) & ~RealAlign;

	return (void*)Address;
}
