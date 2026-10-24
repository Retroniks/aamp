// ----------------------------------------------------------------
// File: unittest_map.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/container/treemap.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestMap
// Description:	N/A
// ----------------------------------------------------------------
template <template <typename, typename> typename TMapType>
static int TestMap()
{
	// Test construction and basic operations
	{
		TMapType<int, FString> Map0;
		if (!Map0.IsEmpty())
			return __LINE__;
		if (Map0.GetNum() != 0)
			return __LINE__;

		// Insert via operator[]
		Map0[1] = "One";
		Map0[2] = "Two";
		Map0[3] = "Three";

		if (Map0.IsEmpty())
			return __LINE__;
		if (Map0.GetNum() != 3)
			return __LINE__;

		// Test lookup
		if (Map0[1] != "One")
			return __LINE__;
		if (Map0[2] != "Two")
			return __LINE__;
		if (Map0[3] != "Three")
			return __LINE__;
	}

	// Test copy constructor
	{
		TMapType<int, FString> Map1;
		Map1[10] = "Ten";
		Map1[20] = "Twenty";
		Map1[30] = "Thirty";

		TMapType<int, FString> Map2 = Map1;
		if (Map2.GetNum() != 3)
			return __LINE__;
		if (Map2[10] != "Ten")
			return __LINE__;
		if (Map2[20] != "Twenty")
			return __LINE__;
		if (Map2[30] != "Thirty")
			return __LINE__;

		// Original should be unchanged
		if (Map1.GetNum() != 3)
			return __LINE__;
	}

	// Test move semantics
	{
		TMapType<int, FString> Map1;
		Map1[100] = "Hundred";
		Map1[200] = "Two Hundred";

		TMapType<int, FString> Map2 = FMove(Map1);
		if (Map2.GetNum() != 2)
			return __LINE__;
		if (Map2[100] != "Hundred")
			return __LINE__;
		if (Map2[200] != "Two Hundred")
			return __LINE__;

		// Original should be empty after move
		if (Map1.GetNum() != 0)
			return __LINE__;
	}

	// Test assignment operators
	{
		TMapType<int, FString> Map1;
		Map1[5] = "Five";
		Map1[15] = "Fifteen";

		TMapType<int, FString> Map2;
		Map2 = Map1;
		if (Map2.GetNum() != 2)
			return __LINE__;
		if (Map2[5] != "Five")
			return __LINE__;

		TMapType<int, FString> Map3;
		Map3 = FMove(Map2);
		if (Map3.GetNum() != 2)
			return __LINE__;
		if (Map2.GetNum() != 0)
			return __LINE__;
	}

	// Test IsKeyUsed
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";

		if (!Map.IsKeyUsed(1))
			return __LINE__;
		if (!Map.IsKeyUsed(2))
			return __LINE__;
		if (Map.IsKeyUsed(3))
			return __LINE__;
		if (Map.IsKeyUsed(999))
			return __LINE__;
	}

	// Test Insert
	{
		TMapType<int, FString> Map;
		Map.Insert(1, "One");
		Map.Insert(2, "Two");
		Map.Insert(3, "Three");

		if (Map.GetNum() != 3)
			return __LINE__;
		if (Map[1] != "One")
			return __LINE__;
		if (Map[2] != "Two")
			return __LINE__;
		if (Map[3] != "Three")
			return __LINE__;

		// Insert on existing key should replace value
		Map.Insert(2, "Updated Two");
		if (Map.GetNum() != 3)
			return __LINE__;
		if (Map[2] != "Updated Two")
			return __LINE__;
	}

	// Test Find
	{
		TMapType<int, FString> Map;
		Map[10] = "Ten";
		Map[20] = "Twenty";
		Map[30] = "Thirty";

		auto It1 = Map.Find(20);
		if (!It1.IsValid())
			return __LINE__;
		if (*It1 != "Twenty")
			return __LINE__;
		if (It1.GetKey() != 20)
			return __LINE__;

		auto It2 = Map.Find(999);
		if (It2.IsValid())
			return __LINE__;
	}

	// Test const Find
	{
		TMapType<int, FString> Map;
		Map[5] = "Five";
		Map[10] = "Ten";

		const TMapType<int, FString>& ConstMap = Map;
		auto It = ConstMap.Find(10);
		if (!It.IsValid())
			return __LINE__;
		if (*It != "Ten")
			return __LINE__;
		if (It.GetKey() != 10)
			return __LINE__;
	}

	// Test Remove
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";
		Map[3] = "Three";
		Map[4] = "Four";

		if (!Map.Remove(2))
			return __LINE__;
		if (Map.GetNum() != 3)
			return __LINE__;
		if (Map.IsKeyUsed(2))
			return __LINE__;

		// Try removing non-existent key
		if (Map.Remove(999))
			return __LINE__;
		if (Map.GetNum() != 3)
			return __LINE__;
	}

	// Test Remove by iterator
	{
		TMapType<int, FString> Map;
		Map[10] = "Ten";
		Map[20] = "Twenty";
		Map[30] = "Thirty";
		Map[40] = "Forty";

		auto It = Map.Find(20);
		if (!It.IsValid())
			return __LINE__;

		Map.Remove(It);
		if (Map.GetNum() != 3)
			return __LINE__;
		if (Map.IsKeyUsed(20))
			return __LINE__;
	}

	// Test Remove by iterator - only element
	{
		TMapType<int, FString> Map;
		Map[1] = "One";

		auto It = Map.Find(1);
		if (!It.IsValid())
			return __LINE__;

		auto NextIt = Map.Remove(It);
		if (!Map.IsEmpty())
			return __LINE__;
		if (NextIt.IsValid())
			return __LINE__;
	}

	// Test Remove by iterator - last element of multi-element map
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";
		Map[3] = "Three";

		auto It = Map.Find(3);
		if (!It.IsValid())
			return __LINE__;

		auto NextIt = Map.Remove(It);
		if (Map.GetNum() != 2)
			return __LINE__;
		if (NextIt.IsValid())
			return __LINE__;
	}

	// Test Remove by iterator - drain entire map
	{
		TMapType<int, FString> Map;
		Map[2] = "Two";
		Map[4] = "Four";
		Map[6] = "Six";

		for (auto It = Map.begin(); It != Map.end(); )
			It = Map.Remove(It);

		if (!Map.IsEmpty())
			return __LINE__;
	}

	// Test Clear
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";
		Map[3] = "Three";

		Map.Clear();
		if (!Map.IsEmpty())
			return __LINE__;
		if (Map.GetNum() != 0)
			return __LINE__;
	}

	// Test Reserve
	{
		TMapType<int, FString> Map;
		Map.Reserve(100);

		// Should still be empty but have capacity
		if (!Map.IsEmpty())
			return __LINE__;

		// Fill it up
		for (int i = 0; i < 50; i++)
			Map[i] = FStringFormat("Value%d", i);

		if (Map.GetNum() != 50)
			return __LINE__;
	}

	// Test iterators with range-based for loop
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";
		Map[3] = "Three";

		int Count = 0;
		for (const auto& Value : Map)
		{
			Count++;
			if (Value.IsEmpty())
				return __LINE__;
		}

		if (Count != 3)
			return __LINE__;
	}

	// Test iterator traversal
	{
		TMapType<int, FString> Map;
		Map[5] = "Five";
		Map[10] = "Ten";
		Map[15] = "Fifteen";

		auto It = Map.GetIterator();
		if (!It.IsValid())
			return __LINE__;

		int Count = 0;
		while (It.IsValid())
		{
			Count++;
			++It;
		}

		if (Count != 3)
			return __LINE__;
	}

	// Test const iterator
	{
		TMapType<int, FString> Map;
		Map[100] = "Hundred";
		Map[200] = "Two Hundred";

		const TMapType<int, FString>& ConstMap = Map;
		auto It = ConstMap.GetIterator();
		if (!It.IsValid())
			return __LINE__;

		int Count = 0;
		while (It.IsValid())
		{
			Count++;
			++It;
		}

		if (Count != 2)
			return __LINE__;
	}

	// Test equality operators
	{
		TMapType<int, FString> Map1;
		Map1[1] = "One";
		Map1[2] = "Two";

		TMapType<int, FString> Map2;
		Map2[1] = "One";
		Map2[2] = "Two";

		if (!(Map1 == Map2))
			return __LINE__;
		if (Map1 != Map2)
			return __LINE__;

		TMapType<int, FString> Map3;
		Map3[1] = "One";
		Map3[3] = "Three";

		if (Map1 == Map3)
			return __LINE__;
		if (!(Map1 != Map3))
			return __LINE__;
	}

	// Test with complex types
	{
		TMapType<FString, int> Map;
		Map[FString("Alpha")] = 1;
		Map[FString("Beta")] = 2;
		Map[FString("Gamma")] = 3;

		if (Map.GetNum() != 3)
			return __LINE__;
		if (Map[FString("Beta")] != 2)
			return __LINE__;

		if (!Map.IsKeyUsed(FString("Alpha")))
			return __LINE__;
		if (Map.IsKeyUsed(FString("Delta")))
			return __LINE__;
	}

	// Test insertion order doesn't matter for equality
	{
		TMapType<int, FString> Map1;
		Map1[3] = "Three";
		Map1[1] = "One";
		Map1[2] = "Two";

		TMapType<int, FString> Map2;
		Map2[1] = "One";
		Map2[2] = "Two";
		Map2[3] = "Three";

		// Should be equal regardless of insertion order
		if (!(Map1 == Map2))
			return __LINE__;
	}

	// Test operator[] creates default value
	{
		TMapType<int, int> Map;
		int Value = Map[999]; // Should create entry with default value
		(void)Value;

		if (!Map.IsKeyUsed(999))
			return __LINE__;
		if (Map.GetNum() != 1)
			return __LINE__;
	}

	// Test const operator[] with assertion (should assert if key not found)
	{
		TMapType<int, FString> Map;
		Map[1] = "One";

		const TMapType<int, FString>& ConstMap = Map;
		FString Value = ConstMap[1]; // Should work
		if (Value != "One")
			return __LINE__;
	}

	// Test empty map iterators
	{
		TMapType<int, FString> Map;

		int Count = 0;
		for (const auto& Value : Map)
		{
			(void)Value;
			Count++;
		}

		if (Count != 0)
			return __LINE__;
	}

	// Test large map
	{
		TMapType<int, int> Map;
		const int nElements = 1000;

		for (int i = 0; i < nElements; i++)
			Map[i] = i * 2;

		if (Map.GetNum() != nElements)
			return __LINE__;

		// Verify all elements
		for (int i = 0; i < nElements; i++)
		{
			if (Map[i] != i * 2)
				return __LINE__;
		}

		// Remove half
		for (int i = 0; i < nElements; i += 2)
		{
			if (!Map.Remove(i))
				return __LINE__;
		}

		if (Map.GetNum() != nElements / 2)
			return __LINE__;

		// Verify remaining elements
		for (int i = 1; i < nElements; i += 2)
		{
			if (!Map.IsKeyUsed(i))
				return __LINE__;
			if (Map[i] != i * 2)
				return __LINE__;
		}
	}

	// Test updating values
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";

		// Update existing values
		Map[1] = "Updated One";
		Map[2] = "Updated Two";

		if (Map.GetNum() != 2)
			return __LINE__;
		if (Map[1] != "Updated One")
			return __LINE__;
		if (Map[2] != "Updated Two")
			return __LINE__;
	}

	// Test with nested maps
	{
		TMapType<int, TMapType<FString, int>> NestedMap;

		TMapType<FString, int> Inner1;
		Inner1[FString("A")] = 1;
		Inner1[FString("B")] = 2;
		NestedMap[1] = Inner1;

		TMapType<FString, int> Inner2;
		Inner2[FString("C")] = 3;
		Inner2[FString("D")] = 4;
		NestedMap[2] = Inner2;

		if (NestedMap.GetNum() != 2)
			return __LINE__;
		if (NestedMap[1][FString("A")] != 1)
			return __LINE__;
		if (NestedMap[2][FString("D")] != 4)
			return __LINE__;
	}

	// Test iterator-based removal pattern (It = map.Remove(It))
	{
		TMapType<int, FString> Map;
		Map[1] = "One";
		Map[2] = "Two";
		Map[3] = "Three";
		Map[4] = "Four";
		Map[5] = "Five";
		Map[6] = "Six";
		Map[7] = "Seven";
		Map[8] = "Eight";

		// Remove all even keys using iterator pattern
		for (auto It = Map.begin(); It != Map.end(); )
		{
			if (It.GetKey() % 2 == 0)
				It = Map.Remove(It);
			else
				++It;
		}

		if (Map.GetNum() != 4)
			return __LINE__;

		// Verify only odd keys remain
		if (Map.IsKeyUsed(2) || Map.IsKeyUsed(4) || Map.IsKeyUsed(6) || Map.IsKeyUsed(8))
			return __LINE__;
		if (!Map.IsKeyUsed(1) || !Map.IsKeyUsed(3) || !Map.IsKeyUsed(5) || !Map.IsKeyUsed(7))
			return __LINE__;

		// Verify values are correct
		if (Map[1] != "One" || Map[3] != "Three" || Map[5] != "Five" || Map[7] != "Seven")
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FFlatMap
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FFlatMap()
{
	// Test FFlatMap
	const int Result = TestMap<FFlatMap>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FFlatMap", nullptr, FUnitTest_FFlatMap);

// ----------------------------------------------------------------
// Function:	FUnitTest_FTreeMap
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FTreeMap()
{
	// Test FTreeMap
	const int Result = TestMap<FTreeMap>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FTreeMap", nullptr, FUnitTest_FTreeMap);

// ----------------------------------------------------------------
// Struct:		LLiveCounted
// Description:	Value that counts its live instances
// ----------------------------------------------------------------
struct LLiveCounted
{
	LLiveCounted() { ms_nLive++; }
	LLiveCounted(const LLiveCounted&) { ms_nLive++; }
	LLiveCounted(LLiveCounted&&) noexcept { ms_nLive++; }
	~LLiveCounted() { ms_nLive--; }

	LLiveCounted& operator = (const LLiveCounted&) = default;
	LLiveCounted& operator = (LLiveCounted&&) noexcept = default;

	static inline int ms_nLive = 0;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FHashMap
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FHashMap()
{
	// Test FHashMap
	const int Result = TestMap<FHashMap>();
	if (Result != 0)
		return Result;

	// Test Clear resets the tombstones so they do not fill the buckets
	{
		FHashMap<int, int> Map;
		for (int iRound = 0; iRound < 100; iRound++)
		{
			for (int i = 0; i < 8; i++)
				Map.Insert(iRound * 100 + i, i);
			for (int i = 0; i < 8; i++)
				Map.Remove(iRound * 100 + i);

			Map.Clear();
		}

		Map.Insert(1, 1);
		if (Map.GetNum() != 1 || !Map.IsKeyUsed(1))
			return __LINE__;
	}

	// Test growing destroys every value once
	{
		{
			FHashMap<int, LLiveCounted> Map;
			for (int i = 0; i < 1000; i++)
				Map.Insert(i, LLiveCounted());
		}

		if (LLiveCounted::ms_nLive != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FHashMap", nullptr, FUnitTest_FHashMap);
