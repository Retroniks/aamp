// ----------------------------------------------------------------
// File: indexpool.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "array.h"

// ----------------------------------------------------------------
// Class:		FIndexPool
// Description: N/A
// ----------------------------------------------------------------
class FIndexPool
{
public:
	FIndexPool();
	FIndexPool(int nSize);

	// Returns an unused index or -1 if all are used
	int Alloc();
	// Recycle a previously allocated index
	void Free(int iIndex);
	// Returns true if full
	bool IsFull() const { return m_iFree == -1; }

private:
	FFixedArray<int> m_iNext;
	int m_iFree;
};

// ----------------------------------------------------------------
// Class:		FTrackedIndexPool
// Description: Same as FIndexPool but also keeps a list of currently allocated indices
// ----------------------------------------------------------------
class FTrackedIndexPool : public FIndexPool
{
public:
	FTrackedIndexPool();
	FTrackedIndexPool(int nSize);

	// Returns an unused index or -1 if all are used
	int Alloc();
	// Recycle a previously allocated index
	void Free(int iIndex);
	// Returns true if full
	bool IsFull() const { return FIndexPool::IsFull(); }
	// Returns all currently allocated indices
	const FArray<int>& GetAllocated() const { return m_Allocated; }

private:
	FArray<int> m_Allocated;
};
