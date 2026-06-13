// ----------------------------------------------------------------
// File: unittest_list.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/list.h>
#include <framework/base/container/string.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FList
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FList()
{
	// Test default construction
	{
		FList<int> List;
		if (!List.IsEmpty())
			return __LINE__;
		if (List.GetLength() != 0)
			return __LINE__;
	}

	// Test GetBegin and GetEnd on empty list
	{
		FList<int> List;

		auto Begin = List.GetBegin();
		auto End = List.GetEnd();

		if (!(Begin == End))
			return __LINE__;

		// Verify loop doesn't execute on empty list
		int Count = 0;
		for (auto It = List.GetBegin(); It != List.GetEnd(); ++It)
			Count++;

		if (Count != 0)
			return __LINE__;
	}

	// Test PushBack
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		if (List.IsEmpty())
			return __LINE__;
		if (List.GetLength() != 3)
			return __LINE__;
	}

	// Test GetFirst and GetLast
	{
		FList<int> List;

		List.PushBack(5);
		List.PushBack(15);
		List.PushBack(25);

		if (List.GetFirst() != 5)
			return __LINE__;
		if (List.GetLast() != 25)
			return __LINE__;
	}

	// Test PushFront
	{
		FList<int> List;

		List.PushBack(20);
		List.PushBack(30);
		List.PushFront(10);

		if (List.GetLength() != 3)
			return __LINE__;
		if (List.GetFirst() != 10)
			return __LINE__;
	}

	// Test iterator traversal
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.PushBack(3);
		List.PushBack(4);

		int Expected = 1;
		for (auto It = List.GetBegin(); It != List.GetEnd(); ++It)
		{
			if (*It != Expected)
				return __LINE__;
			Expected++;
		}

		if (Expected != 5)
			return __LINE__;
	}

	// Test iterator postfix increment
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		auto It = List.GetBegin();
		if (*It != 10)
			return __LINE__;

		auto It2 = It++;
		if (*It2 != 10)
			return __LINE__;
		if (*It != 20)
			return __LINE__;
	}

	// Test iterator prefix decrement
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		auto It = List.GetEnd();
		--It;
		if (*It != 30)
			return __LINE__;

		--It;
		if (*It != 20)
			return __LINE__;
	}

	// Test iterator postfix decrement
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		auto It = List.GetEnd();
		It--;
		if (*It != 30)
			return __LINE__;

		auto It2 = It--;
		if (*It2 != 30)
			return __LINE__;
		if (*It != 20)
			return __LINE__;
	}

	// Test iterator assignment
	{
		FList<int> List;

		List.PushBack(100);
		List.PushBack(200);

		auto It1 = List.GetBegin();
		auto It2 = List.GetBegin();
		++It2;

		if (*It1 != 100)
			return __LINE__;
		if (*It2 != 200)
			return __LINE__;

		It1 = It2;
		if (*It1 != 200)
			return __LINE__;
	}

	// Test iterator equality
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);

		auto It1 = List.GetBegin();
		auto It2 = List.GetBegin();

		if (!(It1 == It2))
			return __LINE__;

		++It2;
		if (It1 == It2)
			return __LINE__;
	}

	// Test iterator inequality
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);

		auto It1 = List.GetBegin();
		auto It2 = List.GetBegin();

		if (It1 != It2)
			return __LINE__;

		++It2;
		if (!(It1 != It2))
			return __LINE__;
	}

	// Test iterator arrow operator
	{
		FList<FString> List;

		List.PushBack(FString("Hello"));
		List.PushBack(FString("World"));

		auto It = List.GetBegin();
		if (It->GetLength() != 5)
			return __LINE__;

		++It;
		if (It->GetLength() != 5)
			return __LINE__;
	}

	// Test Insert at specific position
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(30);

		auto It = List.GetBegin();
		++It;
		List.Insert(It, 20);

		if (List.GetLength() != 3)
			return __LINE__;

		// Verify order: 10, 20, 30
		It = List.GetBegin();
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 20)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
	}

	// Test Remove
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		auto It = List.GetBegin();
		++It;

		if (!List.Remove(It))
			return __LINE__;

		if (List.GetLength() != 2)
			return __LINE__;

		// Verify remaining elements: 10, 30
		It = List.GetBegin();
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
	}

	// Test RemoveFirst
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.PushBack(3);

		if (!List.RemoveFirst())
			return __LINE__;

		if (List.GetLength() != 2)
			return __LINE__;
		if (List.GetFirst() != 2)
			return __LINE__;
	}

	// Test PopBack
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.PushBack(3);

		if (!List.PopBack())
			return __LINE__;

		if (List.GetLength() != 2)
			return __LINE__;
		if (List.GetLast() != 2)
			return __LINE__;
	}

	// Test Remove at end (should fail)
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);

		auto It = List.GetEnd();
		if (List.Remove(It))
			return __LINE__;

		if (List.GetLength() != 2)
			return __LINE__;
	}

	// Test Clear
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.PushBack(3);
		List.PushBack(4);
		List.PushBack(5);

		if (List.GetLength() != 5)
			return __LINE__;

		List.Clear();

		if (!List.IsEmpty())
			return __LINE__;
		if (List.GetLength() != 0)
			return __LINE__;
	}

	// Test Clear and reuse
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.Clear();

		List.PushBack(10);
		List.PushBack(20);

		if (List.GetLength() != 2)
			return __LINE__;
		if (List.GetFirst() != 10)
			return __LINE__;
		if (List.GetLast() != 20)
			return __LINE__;
	}

	// Test copy constructor
	{
		FList<int> List1;

		List1.PushBack(5);
		List1.PushBack(10);
		List1.PushBack(15);

		FList<int> List2 = List1;

		if (List2.GetLength() != 3)
			return __LINE__;
		if (List2.GetFirst() != 5)
			return __LINE__;
		if (List2.GetLast() != 15)
			return __LINE__;

		// Verify List1 is unchanged
		if (List1.GetLength() != 3)
			return __LINE__;
	}

	// Test with string type
	{
		FList<FString> List;

		List.PushBack(FString("Alpha"));
		List.PushBack(FString("Beta"));
		List.PushBack(FString("Gamma"));

		if (List.GetLength() != 3)
			return __LINE__;
		if (List.GetFirst() != "Alpha")
			return __LINE__;
		if (List.GetLast() != "Gamma")
			return __LINE__;

		auto It = List.GetBegin();
		++It;
		if (*It != "Beta")
			return __LINE__;
	}

	// Test multiple insertions at beginning
	{
		FList<int> List;

		List.PushFront(30);
		List.PushFront(20);
		List.PushFront(10);

		if (List.GetLength() != 3)
			return __LINE__;

		// Should be: 10, 20, 30
		auto It = List.GetBegin();
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 20)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
	}

	// Test multiple removes
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.PushBack(3);
		List.PushBack(4);
		List.PushBack(5);

		List.RemoveFirst();
		List.PopBack();

		if (List.GetLength() != 3)
			return __LINE__;
		if (List.GetFirst() != 2)
			return __LINE__;
		if (List.GetLast() != 4)
			return __LINE__;
	}

	// Test empty list operations
	{
		FList<int> List;

		if (List.RemoveFirst())
			return __LINE__;
		if (List.PopBack())
			return __LINE__;

		List.Clear();

		if (!List.IsEmpty())
			return __LINE__;
	}

	// Test single element list
	{
		FList<int> List;

		List.PushBack(42);

		if (List.GetLength() != 1)
			return __LINE__;
		if (List.GetFirst() != 42)
			return __LINE__;
		if (List.GetLast() != 42)
			return __LINE__;

		List.RemoveFirst();

		if (!List.IsEmpty())
			return __LINE__;
	}

	// Test alternating insert and remove
	{
		FList<int> List;

		List.PushBack(1);
		List.PushBack(2);
		List.RemoveFirst();
		List.PushBack(3);
		List.PushBack(4);
		List.PopBack();

		if (List.GetLength() != 2)
			return __LINE__;
		if (List.GetFirst() != 2)
			return __LINE__;
		if (List.GetLast() != 3)
			return __LINE__;
	}

	// Test large list
	{
		FList<int> List;
		const int nElements = 100;

		for (int i = 0; i < nElements; i++)
			List.PushBack(i);

		if (List.GetLength() != nElements)
			return __LINE__;

		// Verify contents
		int Expected = 0;
		for (auto It = List.GetBegin(); It != List.GetEnd(); ++It)
		{
			if (*It != Expected)
				return __LINE__;
			Expected++;
		}

		// Remove half
		for (int i = 0; i < nElements / 2; i++)
			List.RemoveFirst();

		if (List.GetLength() != nElements / 2)
			return __LINE__;
		if (List.GetFirst() != nElements / 2)
			return __LINE__;
	}

	// Test iterator modification through dereference
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		auto It = List.GetBegin();
		++It;
		*It = 99;

		It = List.GetBegin();
		++It;
		if (*It != 99)
			return __LINE__;
	}

	// Test operator== with equal lists
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(1);
		List1.PushBack(2);
		List1.PushBack(3);

		List2.PushBack(1);
		List2.PushBack(2);
		List2.PushBack(3);

		if (!(List1 == List2))
			return __LINE__;
	}

	// Test operator== with different sizes
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(1);
		List1.PushBack(2);

		List2.PushBack(1);
		List2.PushBack(2);
		List2.PushBack(3);

		if (List1 == List2)
			return __LINE__;
	}

	// Test operator== with different values
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(1);
		List1.PushBack(2);
		List1.PushBack(3);

		List2.PushBack(1);
		List2.PushBack(99);
		List2.PushBack(3);

		if (List1 == List2)
			return __LINE__;
	}

	// Test operator== with empty lists
	{
		FList<int> List1;
		FList<int> List2;

		if (!(List1 == List2))
			return __LINE__;
	}

	// Test operator!= with equal lists
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(10);
		List1.PushBack(20);

		List2.PushBack(10);
		List2.PushBack(20);

		if (List1 != List2)
			return __LINE__;
	}

	// Test operator!= with different lists
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(10);
		List1.PushBack(20);

		List2.PushBack(10);
		List2.PushBack(30);

		if (!(List1 != List2))
			return __LINE__;
	}

	// Test copy assignment operator
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(5);
		List1.PushBack(10);
		List1.PushBack(15);

		List2.PushBack(100);

		List2 = List1;

		if (List2.GetLength() != 3)
			return __LINE__;
		if (List2.GetFirst() != 5)
			return __LINE__;
		if (List2.GetLast() != 15)
			return __LINE__;

		// Verify List1 is unchanged
		if (List1.GetLength() != 3)
			return __LINE__;

		// Verify they are equal
		if (!(List1 == List2))
			return __LINE__;
	}

	// Test move assignment operator
	{
		FList<int> List1;
		FList<int> List2;

		List1.PushBack(5);
		List1.PushBack(10);
		List1.PushBack(15);

		List2.PushBack(100);

		List2 = static_cast<FList<int>&&>(List1);

		if (List2.GetLength() != 3)
			return __LINE__;
		if (List2.GetFirst() != 5)
			return __LINE__;
		if (List2.GetLast() != 15)
			return __LINE__;

		// Verify List1 is now empty
		if (!List1.IsEmpty())
			return __LINE__;
	}

	// Test Sort with default comparison
	{
		FList<int> List;

		List.PushBack(30);
		List.PushBack(10);
		List.PushBack(50);
		List.PushBack(20);
		List.PushBack(40);

		List.Sort();

		if (List.GetLength() != 5)
			return __LINE__;

		// Verify sorted order: 10, 20, 30, 40, 50
		auto It = List.GetBegin();
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 20)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
		++It;
		if (*It != 40)
			return __LINE__;
		++It;
		if (*It != 50)
			return __LINE__;
	}

	// Test Sort on empty list
	{
		FList<int> List;
		List.Sort();

		if (!List.IsEmpty())
			return __LINE__;
	}

	// Test Sort on single element
	{
		FList<int> List;
		List.PushBack(42);
		List.Sort();

		if (List.GetLength() != 1)
			return __LINE__;
		if (List.GetFirst() != 42)
			return __LINE__;
	}

	// Test Sort on already sorted list
	{
		FList<int> List;

		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(30);

		List.Sort();

		auto It = List.GetBegin();
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 20)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
	}

	// Test Sort with custom comparison function (descending order)
	{
		auto CompareDescending = [](const int& a, const int& b, void*) -> bool
		{
			return a > b;
		};

		FList<int> List;

		List.PushBack(30);
		List.PushBack(10);
		List.PushBack(50);
		List.PushBack(20);
		List.PushBack(40);

		List.Sort(CompareDescending, nullptr);

		// Verify sorted order: 50, 40, 30, 20, 10
		auto It = List.GetBegin();
		if (*It != 50)
			return __LINE__;
		++It;
		if (*It != 40)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
		++It;
		if (*It != 20)
			return __LINE__;
		++It;
		if (*It != 10)
			return __LINE__;
	}

	// Test Sort with strings
	{
		FList<FString> List;

		List.PushBack(FString("Zebra"));
		List.PushBack(FString("Apple"));
		List.PushBack(FString("Mango"));
		List.PushBack(FString("Banana"));

		List.Sort();

		auto It = List.GetBegin();
		if (*It != "Apple")
			return __LINE__;
		++It;
		if (*It != "Banana")
			return __LINE__;
		++It;
		if (*It != "Mango")
			return __LINE__;
		++It;
		if (*It != "Zebra")
			return __LINE__;
	}

	// Test Sort with duplicates
	{
		FList<int> List;

		List.PushBack(30);
		List.PushBack(10);
		List.PushBack(20);
		List.PushBack(10);
		List.PushBack(30);

		List.Sort();

		auto It = List.GetBegin();
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 10)
			return __LINE__;
		++It;
		if (*It != 20)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
		++It;
		if (*It != 30)
			return __LINE__;
	}

	// Test PushBack with move semantics
	{
		FList<FString> List;

		List.PushBack(FString("First"));
		List.PushBack(FString("Second"));
		List.PushBack(FString("Third"));

		if (List.GetLength() != 3)
			return __LINE__;
		if (List.GetFirst() != "First")
			return __LINE__;
		if (List.GetLast() != "Third")
			return __LINE__;
	}

	// Test PushFront with move semantics
	{
		FList<FString> List;

		List.PushFront(FString("Third"));
		List.PushFront(FString("Second"));
		List.PushFront(FString("First"));

		if (List.GetLength() != 3)
			return __LINE__;
		if (List.GetFirst() != "First")
			return __LINE__;
		if (List.GetLast() != "Third")
			return __LINE__;
	}

	// Test Insert with move semantics
	{
		FList<FString> List;

		List.PushBack(FString("First"));
		List.PushBack(FString("Third"));

		auto It = List.GetBegin();
		++It;
		List.Insert(It, FString("Second"));

		if (List.GetLength() != 3)
			return __LINE__;

		It = List.GetBegin();
		if (*It != "First")
			return __LINE__;
		++It;
		if (*It != "Second")
			return __LINE__;
		++It;
		if (*It != "Third")
			return __LINE__;
	}

	// Test explicit move with std::move equivalent
	{
		FList<FString> List;

		FString str1 = "Hello";
		FString str2 = "World";

		List.PushBack(FMove(str1));
		List.PushBack(FMove(str2));

		if (List.GetLength() != 2)
			return __LINE__;
		if (List.GetFirst() != "Hello")
			return __LINE__;
		if (List.GetLast() != "World")
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FList", nullptr, FUnitTest_FList);
