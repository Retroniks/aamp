// ----------------------------------------------------------------
// File: unittest_uniquearray.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/uniquearray.h>
#include <framework/base/container/string.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FUniqueArray
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FUniqueArray()
{
	// Test construction and basic operations
	{
		FUniqueArray<int> Array;
		if (!Array.IsEmpty())
			return __LINE__;
		if (Array.GetNum() != 0)
			return __LINE__;
	}

	// Test Insert with unique elements
	{
		FUniqueArray<int> Array;
		
		if (!Array.Insert(1))
			return __LINE__;
		if (!Array.Insert(2))
			return __LINE__;
		if (!Array.Insert(3))
			return __LINE__;
		
		if (Array.GetNum() != 3)
			return __LINE__;
		if (Array.IsEmpty())
			return __LINE__;
	}

	// Test Insert with duplicate elements (should fail)
	{
		FUniqueArray<int> Array;
		
		if (!Array.Insert(10))
			return __LINE__;
		if (!Array.Insert(20))
			return __LINE__;
		
		// Try to insert duplicates - should return false
		if (Array.Insert(10))
			return __LINE__;
		if (Array.Insert(20))
			return __LINE__;
		
		// Size should remain 2
		if (Array.GetNum() != 2)
			return __LINE__;
	}

	// Test Exists
	{
		FUniqueArray<int> Array;
		Array.Insert(5);
		Array.Insert(10);
		Array.Insert(15);
		
		if (!Array.Exists(5))
			return __LINE__;
		if (!Array.Exists(10))
			return __LINE__;
		if (!Array.Exists(15))
			return __LINE__;
		if (Array.Exists(20))
			return __LINE__;
		if (Array.Exists(0))
			return __LINE__;
	}

	// Test Remove
	{
		FUniqueArray<int> Array;
		Array.Insert(100);
		Array.Insert(200);
		Array.Insert(300);
		
		if (!Array.Remove(200))
			return __LINE__;
		if (Array.GetNum() != 2)
			return __LINE__;
		if (Array.Exists(200))
			return __LINE__;
		
		// Try to remove non-existent element
		if (Array.Remove(999))
			return __LINE__;
		if (Array.GetNum() != 2)
			return __LINE__;
	}

	// Test array access operator
	{
		FUniqueArray<int> Array;
		Array.Insert(10);
		Array.Insert(20);
		Array.Insert(30);
		
		// Array should be sorted
		if (Array[0] != 10)
			return __LINE__;
		if (Array[1] != 20)
			return __LINE__;
		if (Array[2] != 30)
			return __LINE__;
	}

	// Test GetFirst and GetLast
	{
		FUniqueArray<int> Array;
		Array.Insert(5);
		Array.Insert(1);
		Array.Insert(9);
		
		// Should be sorted: 1, 5, 9
		if (Array.GetFirst() != 1)
			return __LINE__;
		if (Array.GetLast() != 9)
			return __LINE__;
	}

	// Test PopBack
	{
		FUniqueArray<int> Array;
		Array.Insert(1);
		Array.Insert(2);
		Array.Insert(3);
		
		Array.PopBack();
		if (Array.GetNum() != 2)
			return __LINE__;
		if (Array.Exists(3))
			return __LINE__;
	}

	// Test Clear
	{
		FUniqueArray<int> Array;
		Array.Insert(1);
		Array.Insert(2);
		Array.Insert(3);
		
		Array.Clear();
		if (!Array.IsEmpty())
			return __LINE__;
		if (Array.GetNum() != 0)
			return __LINE__;
	}

	// Test Reserve
	{
		FUniqueArray<int> Array;
		Array.Reserve(100);
		
		// Should still be empty
		if (!Array.IsEmpty())
			return __LINE__;
		
		// Fill it up
		for (int i = 0; i < 50; i++)
		{
			if (!Array.Insert(i))
				return __LINE__;
		}
		
		if (Array.GetNum() != 50)
			return __LINE__;
	}

	// Test copy constructor
	{
		FUniqueArray<int> Array1;
		Array1.Insert(10);
		Array1.Insert(20);
		Array1.Insert(30);
		
		FUniqueArray<int> Array2 = Array1;
		if (Array2.GetNum() != 3)
			return __LINE__;
		if (!Array2.Exists(10))
			return __LINE__;
		if (!Array2.Exists(20))
			return __LINE__;
		if (!Array2.Exists(30))
			return __LINE__;
		
		// Original should be unchanged
		if (Array1.GetNum() != 3)
			return __LINE__;
	}

	// Test move semantics
	{
		FUniqueArray<int> Array1;
		Array1.Insert(100);
		Array1.Insert(200);
		
		FUniqueArray<int> Array2 = FMove(Array1);
		if (Array2.GetNum() != 2)
			return __LINE__;
		if (!Array2.Exists(100))
			return __LINE__;
		if (!Array2.Exists(200))
			return __LINE__;
		
		// Original should be empty after move
		if (Array1.GetNum() != 0)
			return __LINE__;
	}

	// Test assignment operator
	{
		FUniqueArray<int> Array1;
		Array1.Insert(5);
		Array1.Insert(15);
		
		FUniqueArray<int> Array2;
		Array2 = Array1;
		if (Array2.GetNum() != 2)
			return __LINE__;
		if (!Array2.Exists(5))
			return __LINE__;
		if (!Array2.Exists(15))
			return __LINE__;
	}

	// Test equality operator
	{
		FUniqueArray<int> Array1;
		Array1.Insert(1);
		Array1.Insert(2);
		Array1.Insert(3);
		
		FUniqueArray<int> Array2;
		Array2.Insert(1);
		Array2.Insert(2);
		Array2.Insert(3);
		
		if (!(Array1 == Array2))
			return __LINE__;
		
		Array2.Insert(4);
		if (Array1 == Array2)
			return __LINE__;
	}

	// Test with string type
	{
		FUniqueArray<FString> Array;
		
		if (!Array.Insert(FString("Apple")))
			return __LINE__;
		if (!Array.Insert(FString("Banana")))
			return __LINE__;
		if (!Array.Insert(FString("Cherry")))
			return __LINE__;
		
		// Try duplicate
		if (Array.Insert(FString("Banana")))
			return __LINE__;
		
		if (Array.GetNum() != 3)
			return __LINE__;
		if (!Array.Exists(FString("Apple")))
			return __LINE__;
		if (!Array.Exists(FString("Banana")))
			return __LINE__;
		if (!Array.Exists(FString("Cherry")))
			return __LINE__;
	}

	// Test range-based for loop
	{
		FUniqueArray<int> Array;
		Array.Insert(10);
		Array.Insert(20);
		Array.Insert(30);
		
		int Sum = 0;
		for (const auto& Value : Array)
			Sum += Value;
		
		if (Sum != 60)
			return __LINE__;
	}

	// Test insertion order independence
	{
		FUniqueArray<int> Array1;
		Array1.Insert(3);
		Array1.Insert(1);
		Array1.Insert(2);
		
		FUniqueArray<int> Array2;
		Array2.Insert(1);
		Array2.Insert(2);
		Array2.Insert(3);
		
		// Both should be equal regardless of insertion order
		if (!(Array1 == Array2))
			return __LINE__;
		
		// Both should be sorted
		if (Array1[0] != 1 || Array1[1] != 2 || Array1[2] != 3)
			return __LINE__;
		if (Array2[0] != 1 || Array2[1] != 2 || Array2[2] != 3)
			return __LINE__;
	}

	// Test large array
	{
		FUniqueArray<int> Array;
		const int nElements = 1000;
		
		// Insert in reverse order
		for (int i = nElements - 1; i >= 0; i--)
		{
			if (!Array.Insert(i))
				return __LINE__;
		}
		
		if (Array.GetNum() != nElements)
			return __LINE__;
		
		// Verify sorted order
		for (int i = 0; i < nElements; i++)
		{
			if (Array[i] != i)
				return __LINE__;
		}
		
		// Remove every other element
		for (int i = 0; i < nElements; i += 2)
		{
			if (!Array.Remove(i))
				return __LINE__;
		}
		
		if (Array.GetNum() != nElements / 2)
			return __LINE__;
		
		// Verify remaining elements
		for (int i = 1; i < nElements; i += 2)
		{
			if (!Array.Exists(i))
				return __LINE__;
		}
	}

	// Test GetPtr
	{
		FUniqueArray<int> Array;
		Array.Insert(5);
		Array.Insert(10);
		Array.Insert(15);
		
		const int* pData = Array.GetPtr();
		if (pData[0] != 5 || pData[1] != 10 || pData[2] != 15)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FUniqueArray", nullptr, FUnitTest_FUniqueArray);
