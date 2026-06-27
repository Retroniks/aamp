// ----------------------------------------------------------------
// File: unittest_indexpool.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/indexpool.h>
#include <framework/base/container/array.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FIndexPool
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FIndexPool()
{
	// Test default construction
	{
		FIndexPool Pool;
		if (!Pool.IsFull())
			return __LINE__;

		// Should return -1 when full
		if (Pool.Alloc() != -1)
			return __LINE__;
	}

	// Test construction with size
	{
		FIndexPool Pool(10);
		if (Pool.IsFull())
			return __LINE__;
	}

	// Test Alloc
	{
		FIndexPool Pool(5);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();
		const int i3 = Pool.Alloc();
		const int i4 = Pool.Alloc();

		// Should allocate indices 0-4
		if (i0 != 0)
			return __LINE__;
		if (i1 != 1)
			return __LINE__;
		if (i2 != 2)
			return __LINE__;
		if (i3 != 3)
			return __LINE__;
		if (i4 != 4)
			return __LINE__;

		// Should be full now
		if (!Pool.IsFull())
			return __LINE__;

		// Next alloc should fail
		if (Pool.Alloc() != -1)
			return __LINE__;
	}

	// Test Free
	{
		FIndexPool Pool(5);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();
		(void)i0;
		(void)i2;

		// Free middle index
		Pool.Free(i1);

		if (Pool.IsFull())
			return __LINE__;

		// Next alloc should return the freed index
		const int i3 = Pool.Alloc();
		if (i3 != i1)
			return __LINE__;
	}

	// Test Free and Alloc pattern
	{
		FIndexPool Pool(3);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();

		if (!Pool.IsFull())
			return __LINE__;

		// Free all in reverse order
		Pool.Free(i2);
		Pool.Free(i1);
		Pool.Free(i0);

		if (Pool.IsFull())
			return __LINE__;

		// Alloc should now return in LIFO order (stack behavior)
		const int i3 = Pool.Alloc();
		const int i4 = Pool.Alloc();
		const int i5 = Pool.Alloc();

		if (i3 != i0)
			return __LINE__;
		if (i4 != i1)
			return __LINE__;
		if (i5 != i2)
			return __LINE__;
	}

	// Test alternating alloc/free
	{
		FIndexPool Pool(10);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();

		Pool.Free(i0);

		const int i2 = Pool.Alloc();
		if (i2 != i0)
			return __LINE__;

		const int i3 = Pool.Alloc();
		if (i3 != 2)
			return __LINE__;

		Pool.Free(i1);
		Pool.Free(i2);

		const int i4 = Pool.Alloc();
		if (i4 != i2)
			return __LINE__;

		const int i5 = Pool.Alloc();
		if (i5 != i1)
			return __LINE__;
	}

	// Test full allocation and deallocation
	{
		const int nSize = 100;
		FIndexPool Pool(nSize);

		int Indices[100];

		// Allocate all
		for (int i = 0; i < nSize; i++)
		{
			Indices[i] = Pool.Alloc();
			if (Indices[i] != i)
				return __LINE__;
		}

		if (!Pool.IsFull())
			return __LINE__;

		// Free all
		for (int i = 0; i < nSize; i++)
			Pool.Free(Indices[i]);

		if (Pool.IsFull())
			return __LINE__;

		// Reallocate all
		for (int i = 0; i < nSize; i++)
		{
			const int iIndex = Pool.Alloc();
			if (iIndex < 0 || iIndex >= nSize)
				return __LINE__;
		}

		if (!Pool.IsFull())
			return __LINE__;
	}

	// Test single element pool
	{
		FIndexPool Pool(1);

		const int i0 = Pool.Alloc();
		if (i0 != 0)
			return __LINE__;

		if (!Pool.IsFull())
			return __LINE__;

		Pool.Free(i0);

		if (Pool.IsFull())
			return __LINE__;

		const int i1 = Pool.Alloc();
		if (i1 != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FIndexPool", nullptr, FUnitTest_FIndexPool);

// ----------------------------------------------------------------
// Function:	FUnitTest_FIndexPoolWithList
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FIndexPoolWithList()
{
	// Test default construction
	{
		FTrackedIndexPool Pool;
		if (!Pool.IsFull())
			return __LINE__;

		if (Pool.Alloc() != -1)
			return __LINE__;

		if (Pool.GetAllocated().GetNum() != 0)
			return __LINE__;
	}

	// Test construction with size
	{
		FTrackedIndexPool Pool(10);
		if (Pool.IsFull())
			return __LINE__;

		if (Pool.GetAllocated().GetNum() != 0)
			return __LINE__;
	}

	// Test Alloc updates allocated list
	{
		FTrackedIndexPool Pool(5);

		const int i0 = Pool.Alloc();
		if (Pool.GetAllocated().GetNum() != 1)
			return __LINE__;
		if (Pool.GetAllocated()[0] != i0)
			return __LINE__;

		const int i1 = Pool.Alloc();
		(void)i1;
		if (Pool.GetAllocated().GetNum() != 2)
			return __LINE__;

		const int i2 = Pool.Alloc();
		(void)i2;
		if (Pool.GetAllocated().GetNum() != 3)
			return __LINE__;
	}

	// Test Free updates allocated list
	{
		FTrackedIndexPool Pool(5);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();
		(void)i0;
		(void)i2;

		if (Pool.GetAllocated().GetNum() != 3)
			return __LINE__;

		Pool.Free(i1);

		if (Pool.GetAllocated().GetNum() != 2)
			return __LINE__;

		// Verify i1 is no longer in allocated list
		bool bFoundI1 = false;
		for (int i = 0; i < Pool.GetAllocated().GetNum(); i++)
		{
			if (Pool.GetAllocated()[i] == i1)
				bFoundI1 = true;
		}
		if (bFoundI1)
			return __LINE__;
	}

	// Test allocated list contents
	{
		FTrackedIndexPool Pool(10);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();

		const auto& Allocated = Pool.GetAllocated();

		if (Allocated.GetNum() != 3)
			return __LINE__;

		// Verify all allocated indices are in the list
		bool bFoundI0 = false;
		bool bFoundI1 = false;
		bool bFoundI2 = false;

		for (int i = 0; i < Allocated.GetNum(); i++)
		{
			if (Allocated[i] == i0) bFoundI0 = true;
			if (Allocated[i] == i1) bFoundI1 = true;
			if (Allocated[i] == i2) bFoundI2 = true;
		}

		if (!bFoundI0 || !bFoundI1 || !bFoundI2)
			return __LINE__;
	}

	// Test full allocation tracking
	{
		FTrackedIndexPool Pool(5);

		Pool.Alloc();
		Pool.Alloc();
		Pool.Alloc();
		Pool.Alloc();
		Pool.Alloc();

		if (!Pool.IsFull())
			return __LINE__;

		if (Pool.GetAllocated().GetNum() != 5)
			return __LINE__;
	}

	// Test complex alloc/free pattern
	{
		FTrackedIndexPool Pool(10);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();
		const int i3 = Pool.Alloc();

		Pool.Free(i1);
		Pool.Free(i2);

		if (Pool.GetAllocated().GetNum() != 2)
			return __LINE__;

		const int i4 = Pool.Alloc();
		const int i5 = Pool.Alloc();

		if (Pool.GetAllocated().GetNum() != 4)
			return __LINE__;

		// Verify allocated list contains correct indices
		// Note: i4 and i5 are reallocated indices (likely i2 and i1 due to LIFO)
		const auto& Allocated = Pool.GetAllocated();
		bool bFoundI0 = false;
		bool bFoundI3 = false;
		bool bFoundI4 = false;
		bool bFoundI5 = false;

		for (int i = 0; i < Allocated.GetNum(); i++)
		{
			if (Allocated[i] == i0) bFoundI0 = true;
			if (Allocated[i] == i3) bFoundI3 = true;
			if (Allocated[i] == i4) bFoundI4 = true;
			if (Allocated[i] == i5) bFoundI5 = true;
		}

		if (!bFoundI0 || !bFoundI3 || !bFoundI4 || !bFoundI5)
			return __LINE__;

		// Verify the count is exactly 4 (no duplicates, no missing)
		if (Allocated.GetNum() != 4)
			return __LINE__;
	}

	// Test clearing all allocations
	{
		FTrackedIndexPool Pool(10);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();
		const int i3 = Pool.Alloc();
		const int i4 = Pool.Alloc();

		if (Pool.GetAllocated().GetNum() != 5)
			return __LINE__;

		Pool.Free(i0);
		Pool.Free(i1);
		Pool.Free(i2);
		Pool.Free(i3);
		Pool.Free(i4);

		if (Pool.GetAllocated().GetNum() != 0)
			return __LINE__;

		if (Pool.IsFull())
			return __LINE__;
	}

	// Test reallocation after freeing
	{
		FTrackedIndexPool Pool(5);

		const int i0 = Pool.Alloc();
		const int i1 = Pool.Alloc();
		const int i2 = Pool.Alloc();

		Pool.Free(i1);

		const int i3 = Pool.Alloc();

		// Allocated list should have 3 elements: i0, i2, i3
		// Note: i3 is likely the same index as i1 (LIFO reuse)
		if (Pool.GetAllocated().GetNum() != 3)
			return __LINE__;

		bool bFoundI0 = false;
		bool bFoundI2 = false;
		bool bFoundI3 = false;

		const auto& Allocated = Pool.GetAllocated();
		for (int i = 0; i < Allocated.GetNum(); i++)
		{
			if (Allocated[i] == i0) bFoundI0 = true;
			if (Allocated[i] == i2) bFoundI2 = true;
			if (Allocated[i] == i3) bFoundI3 = true;
		}

		if (!bFoundI0 || !bFoundI2 || !bFoundI3)
			return __LINE__;
		
		// Verify the count is exactly 3 (no duplicates)
		if (Allocated.GetNum() != 3)
			return __LINE__;
	}

	// Test large pool
	{
		const int nSize = 100;
		FTrackedIndexPool Pool(nSize);

		// Allocate half
		for (int i = 0; i < nSize / 2; i++)
			Pool.Alloc();

		if (Pool.GetAllocated().GetNum() != nSize / 2)
			return __LINE__;

		// Store indices to free (copy them first since the list will change)
		FArray<int> IndicesToFree;
		const auto& Allocated = Pool.GetAllocated();
		for (int i = 0; i < nSize / 4; i++)
			IndicesToFree.PushBack(Allocated[i * 2]);

		// Free every other allocated
		for (int i = 0; i < IndicesToFree.GetNum(); i++)
			Pool.Free(IndicesToFree[i]);

		if (Pool.GetAllocated().GetNum() != nSize / 4)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FTrackedIndexPool", nullptr, FUnitTest_FIndexPoolWithList);
