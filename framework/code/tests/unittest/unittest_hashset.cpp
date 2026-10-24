// ----------------------------------------------------------------
// File: unittest_hashset.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/container/hashset.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FHashSet
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FHashSet()
{
	// Test construction
	{
		const FHashSet<int> Set;
		if (!Set.IsEmpty())
			return __LINE__;
		if (Set.GetNum() != 0)
			return __LINE__;
		if (Set.Exists(0))
			return __LINE__;
		if (Set.begin() != Set.end())
			return __LINE__;
	}

	// Test Insert, Exists and duplicates
	{
		FHashSet<int> Set;
		if (!Set.Insert(1) || !Set.Insert(2) || !Set.Insert(3))
			return __LINE__;
		if (Set.Insert(2))
			return __LINE__;
		if (Set.GetNum() != 3)
			return __LINE__;
		if (!Set.Exists(1) || !Set.Exists(2) || !Set.Exists(3))
			return __LINE__;
		if (Set.Exists(0) || Set.Exists(4))
			return __LINE__;
	}

	// Test Remove and insert after remove
	{
		FHashSet<int> Set;
		Set.Insert(10);
		Set.Insert(20);
		Set.Insert(30);

		if (!Set.Remove(20))
			return __LINE__;
		if (Set.Remove(20))
			return __LINE__;
		if (Set.Remove(40))
			return __LINE__;
		if (Set.GetNum() != 2)
			return __LINE__;
		if (Set.Exists(20) || !Set.Exists(10) || !Set.Exists(30))
			return __LINE__;

		if (!Set.Insert(20))
			return __LINE__;
		if (Set.GetNum() != 3 || !Set.Exists(20))
			return __LINE__;
	}

	// Test growth with many keys
	{
		FHashSet<uint64> Set;
		for (uint64 i = 0; i < 10000; i++)
		{
			if (!Set.Insert(i * 0x9E3779B97F4A7C15ull))
				return __LINE__;
		}

		if (Set.GetNum() != 10000)
			return __LINE__;

		for (uint64 i = 0; i < 10000; i++)
		{
			if (!Set.Exists(i * 0x9E3779B97F4A7C15ull))
				return __LINE__;
			if (Set.Insert(i * 0x9E3779B97F4A7C15ull))
				return __LINE__;
		}

		if (Set.Exists(10000 * 0x9E3779B97F4A7C15ull))
			return __LINE__;
	}

	// Test Clear keeps the set usable and resets the tombstones
	{
		FHashSet<int> Set;
		for (int iRound = 0; iRound < 100; iRound++)
		{
			for (int i = 0; i < 12; i++)
				Set.Insert(iRound * 100 + i);
			for (int i = 0; i < 12; i += 2)
				Set.Remove(iRound * 100 + i);

			if (Set.GetNum() != 6)
				return __LINE__;

			Set.Clear();
			if (!Set.IsEmpty() || Set.Exists(iRound * 100 + 1))
				return __LINE__;
		}

		if (!Set.Insert(5) || Set.GetNum() != 1)
			return __LINE__;

		Set.ClearAndDeallocate();
		if (!Set.IsEmpty() || Set.Exists(5))
			return __LINE__;
		if (!Set.Insert(5) || !Set.Exists(5))
			return __LINE__;
	}

	// Test many removes and inserts without growing the set
	{
		FHashSet<int> Set;
		for (int i = 0; i < 10000; i++)
		{
			if (!Set.Insert(i))
				return __LINE__;
			if (i >= 8 && !Set.Remove(i - 8))
				return __LINE__;
		}

		if (Set.GetNum() != 8)
			return __LINE__;
		for (int i = 9992; i < 10000; i++)
		{
			if (!Set.Exists(i))
				return __LINE__;
		}
	}

	// Test Reserve
	{
		FHashSet<int> Set;
		Set.Insert(1);
		Set.Reserve(1000);
		if (Set.GetNum() != 1 || !Set.Exists(1))
			return __LINE__;
		for (int i = 2; i <= 1000; i++)
			Set.Insert(i);
		if (Set.GetNum() != 1000)
			return __LINE__;
	}

	// Test iteration
	{
		FHashSet<int> Set;
		for (int i = 1; i <= 100; i++)
			Set.Insert(i);
		Set.Remove(50);

		int nKeys = 0;
		int Sum = 0;
		for (const int Key : Set)
		{
			nKeys++;
			Sum += Key;
		}

		if (nKeys != 99)
			return __LINE__;
		if (Sum != 5050 - 50)
			return __LINE__;
	}

	// Test copy, move and comparison
	{
		FHashSet<int> Set0;
		Set0.Insert(1);
		Set0.Insert(2);
		Set0.Insert(3);

		FHashSet<int> Set1 = Set0;
		if (Set1 != Set0 || Set1.GetNum() != 3 || !Set1.Exists(2))
			return __LINE__;

		Set1.Remove(2);
		if (Set1 == Set0)
			return __LINE__;
		if (!Set0.Exists(2))
			return __LINE__;

		Set1.Insert(4);
		if (Set1 == Set0)
			return __LINE__;

		Set1 = Set0;
		if (Set1 != Set0)
			return __LINE__;

		FHashSet<int> Set2 = FMove(Set1);
		if (Set2 != Set0 || !Set1.IsEmpty() || Set1.Exists(1))
			return __LINE__;

		FHashSet<int> Set3;
		Set3.Insert(9);
		Set3 = FMove(Set2);
		if (Set3 != Set0 || Set3.Exists(9) || !Set2.IsEmpty())
			return __LINE__;

		const FHashSet<int> Empty;
		Set3 = Empty;
		if (!Set3.IsEmpty() || Set3 != Empty)
			return __LINE__;
	}

	// Test string keys
	{
		FHashSet<FString> Set;
		if (!Set.Insert("one") || !Set.Insert("two"))
			return __LINE__;
		if (Set.Insert(FString("one")))
			return __LINE__;
		if (!Set.Exists("two") || Set.Exists("three"))
			return __LINE__;
		if (!Set.Remove("one") || Set.Exists("one"))
			return __LINE__;
		if (Set.GetNum() != 1)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FHashSet", nullptr, FUnitTest_FHashSet);
