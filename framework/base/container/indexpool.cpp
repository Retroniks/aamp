// ----------------------------------------------------------------
// File: indexpool.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "indexpool.h"

// ----------------------------------------------------------------
// Function:	FIndexPool
// Description: N/A
// ----------------------------------------------------------------
FIndexPool::FIndexPool() : m_iFree(-1)
{
}

// ----------------------------------------------------------------
// Function:	FIndexPool
// Description: N/A
// ----------------------------------------------------------------
FIndexPool::FIndexPool(int nSize) : m_iNext(nSize), m_iFree(0)
{
	F_ASSERT(nSize > 0);

	for (int i = 0; i < nSize - 1; i++)
		m_iNext[i] = i + 1;

	m_iNext[nSize - 1] = -1;
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
int FIndexPool::Alloc()
{
	if (IsFull())
		return -1;

	const int iIndex = m_iFree;

	m_iFree = m_iNext[iIndex];
	m_iNext[iIndex] = -1;

	return iIndex;
}

// ----------------------------------------------------------------
// Function:	Free
// Description: N/A
// ----------------------------------------------------------------
void FIndexPool::Free(int iIndex)
{
	F_ASSERT(m_iNext[iIndex] == -1);

	m_iNext[iIndex] = m_iFree;
	m_iFree = iIndex;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FIndexPoolWithList
// Description: N/A
// ----------------------------------------------------------------
FIndexPoolWithList::FIndexPoolWithList() : FIndexPool()
{
}

// ----------------------------------------------------------------
// Function:	FIndexPoolWithList
// Description: N/A
// ----------------------------------------------------------------
FIndexPoolWithList::FIndexPoolWithList(int nSize) : FIndexPool(nSize)
{
	m_Allocated.Reserve(nSize);
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
int FIndexPoolWithList::Alloc()
{
	const int iIndex = FIndexPool::Alloc();
	if (iIndex != -1)
		m_Allocated.PushBack(iIndex);

	return iIndex;
}

// ----------------------------------------------------------------
// Function:	Free
// Description: N/A
// ----------------------------------------------------------------
void FIndexPoolWithList::Free(int iIndex)
{
	FIndexPool::Free(iIndex);
	m_Allocated.RemoveSwap(iIndex);
}