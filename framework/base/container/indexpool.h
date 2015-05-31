// ----------------------------------------------------------------
// File: indexpool.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FIndexPool
// Description: N/A
// ----------------------------------------------------------------
template <int TSize>
class FIndexPool
{
	F_DISALLOW_COPY_AND_ASSIGN(FIndexPool);

public:
	FIndexPool();
	~FIndexPool() { }

	// Returns an unused index or -1 if all are used
	int Alloc();
	// Recycle a previously allocated index
	void Recycle(int index);

	// Returns the number of used indices
	int GetNumUsed() const { return m_nUsed; }
	// Returns a used index
	int GetUsedIndex(int i) const { F_ASSERT(i >= 0 && i < m_nUsed); return m_Indices[i]; }

private:
	int m_Indices[TSize];
	int m_nUsed; 
};

// ----------------------------------------------------------------
// Function:	FIndexPool
// Description: N/A
// ----------------------------------------------------------------
template <int TSize>
FIndexPool<TSize>::FIndexPool()
{
	m_nUsed = 0;

	for (int i = 0; i < TSize; i++)
		m_Indices[i] = i;
}

// ----------------------------------------------------------------
// Function:	Alloc
// Description: N/A
// ----------------------------------------------------------------
template <int TSize>
int FIndexPool<TSize>::Alloc()
{
	if (m_nUsed == TSize)
		return -1;

	return m_Indices[m_nUsed++];
}

// ----------------------------------------------------------------
// Function:	Recycle
// Description: N/A
// ----------------------------------------------------------------
template <int TSize>
void FIndexPool<TSize>::Recycle(int Index)
{
	F_ASSERT(m_nUsed > 0);

	// Find where in the use list 'Index' is
	int iRemove = -1;
	for (int i = 0; i < m_nUsed; i++)
	{
		if (m_Indices[i] == Index)
		{
			iRemove = i;
			break;
		}
	}

	// Move 'Index' to the free list
	const int iSwap = m_nUsed - 1;
	if (iRemove != iSwap)
	{
		F_ASSERT(iRemove != -1);
		FSwap(m_Indices[iRemove], m_Indices[iSwap]);
	}

	m_nUsed--;
}
