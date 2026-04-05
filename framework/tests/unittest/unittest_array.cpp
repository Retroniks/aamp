// ----------------------------------------------------------------
// File: unittest_array.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/random/random.h>
#include <framework/base/container/array.h>
#include <framework/base/container/arrayview.h>
#include <framework/base/container/string.h>
#include "unittest.h"

template <typename T>
using FArrayInplace2 = FArrayInplace<T, 2, true>;

// ----------------------------------------------------------------
// Class:		FArrayTester
// Description:	N/A
// ----------------------------------------------------------------
class FArrayTester
{
public:
	FArrayTester()
	{
		m_pValue = new int(1);
	}
	FArrayTester(const FArrayTester& o) : m_pValue(nullptr)
	{
		operator = (o);
	}
	FArrayTester(FArrayTester&& o) : m_pValue(nullptr)
	{
		operator = (FMove(o));
	}
	~FArrayTester()
	{
		delete m_pValue;
	}
	void operator = (const FArrayTester& o)
	{
		F_ASSERT(o.m_pValue != nullptr && *o.m_pValue == 1);
		int* pNewValue = new int(*o.m_pValue);
		delete m_pValue;
		m_pValue = pNewValue;
	}
	void operator = (FArrayTester&& o)
	{
		F_ASSERT(o.m_pValue != nullptr && *o.m_pValue == 1);
		delete m_pValue;
		m_pValue = o.m_pValue;
		o.m_pValue = nullptr;
	}

private:
	int* m_pValue;
};

// ----------------------------------------------------------------
// Function:	TestArray
// Description:	N/A
// ----------------------------------------------------------------
template <template <typename> typename TArrayType>
static int TestArray()
{
	{
		TArrayType<FString> Array0;
		Array0.PushBack("First String");
		Array0.Expand(8, "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat. Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.");
		Array0.PushBack("Last String");

		TArrayType<FString> Array1 = Array0;

		TArrayType<FString> Array2;
		Array2 = FMove(Array0);
		if (Array0.IsNonEmpty())
			return 1;

		Array0 = FMove(Array2);
		if (Array2.IsNonEmpty())
			return 2;
	}

	{
		TArrayType<FArrayTester> Array0;
		Array0.PushBack(FArrayTester());
		Array0.PushBack(FArrayTester());
		Array0.PushBack(FArrayTester());
		Array0.Expand(33, FArrayTester());
		Array0.InsertAt(10, FArrayTester());
		Array0.RemoveAt(11);
		Array0.RemoveAtSwap(12);

		TArrayType<FArrayTester> Array1;
		Array1.PushBack(FArrayTester());
		Array1.PushBack(FArrayTester());
		Array1.PushBack(FArrayTester());
		Array1.SetNum(128, FArrayTester());

		TArrayType<TArrayType<FArrayTester>> ArrayArray0;
		ArrayArray0.PushBack(Array0);
		ArrayArray0.PushBack(Array1);
		ArrayArray0.PushBack(Array0);
		ArrayArray0.PushBack(Array1);
		ArrayArray0.PushBack(Array1);
		ArrayArray0.PushBack(Array1);
		ArrayArray0.InsertAt(2, Array0);
		ArrayArray0.RemoveAt(1);
		ArrayArray0.RemoveAtSwap(2);
		ArrayArray0.Swap(0, 1);

		TArrayType<TArrayType<FArrayTester>> ArrayArray1;
		ArrayArray1 = ArrayArray0;

		ArrayArray1 = FMove(ArrayArray1);
		ArrayArray1 = FMove(ArrayArray0);
	}

	// Sorting
	{
		const auto CompareFunc = [](const uint32& a, const uint32& b, void*) { return a < b; };

		FRandom Random;
		TArrayType<uint32> Array;
		Array.Reserve(1000);
		for (int i = 0; i < 1000; i++)
			Array.PushBack(Random.RandomUInt32());

		Array.Sort(CompareFunc);

		for (int i = 0; i < Array.GetNum() - 1; i++)
		{
			if (Array[i] > Array[i + 1])
				return 3;
		}
	}

	// Test PushBack with move semantics
	{
		TArrayType<FString> Array;

		Array.PushBack(FString("First"));
		Array.PushBack(FString("Second"));
		Array.PushBack(FString("Third"));

		if (Array.GetNum() != 3)
			return 4;
		if (Array[0] != "First")
			return 5;
		if (Array[1] != "Second")
			return 6;
		if (Array[2] != "Third")
			return 7;
	}

	// Test InsertAt with move semantics
	{
		TArrayType<FString> Array;

		Array.PushBack(FString("First"));
		Array.PushBack(FString("Third"));
		Array.InsertAt(1, FString("Second"));

		if (Array.GetNum() != 3)
			return 8;
		if (Array[0] != "First")
			return 9;
		if (Array[1] != "Second")
			return 10;
		if (Array[2] != "Third")
			return 11;
	}

	// Test explicit move with PushBack
	{
		TArrayType<FString> Array;

		FString str1 = "Hello";
		FString str2 = "World";

		Array.PushBack(FMove(str1));
		Array.PushBack(FMove(str2));

		if (Array.GetNum() != 2)
			return 12;
		if (Array[0] != "Hello")
			return 13;
		if (Array[1] != "World")
			return 14;
	}

	// Test explicit move with InsertAt
	{
		TArrayType<FString> Array;

		FString Str1 = "First";
		FString Str2 = "Second";
		FString Str3 = "Third";

		Array.PushBack(FMove(Str1));
		Array.PushBack(FMove(Str3));
		Array.InsertAt(1, FMove(Str2));

		if (Array.GetNum() != 3)
			return 15;
		if (Array[0] != "First")
			return 16;
		if (Array[1] != "Second")
			return 17;
		if (Array[2] != "Third")
			return 18;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FArray
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FArray()
{
	// Test FArray
	const int Result = TestArray<FArray>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FArray", FUnitTest_FArray);

// ----------------------------------------------------------------
// Function:	FUnitTest_FArrayInplace
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FArrayInplace()
{
	// Test FArrayInplace
	const int Result = TestArray<FArrayInplace2>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FArrayInplace", FUnitTest_FArrayInplace);

// ----------------------------------------------------------------
// Function:	FUnitTest_FArrayView
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FArrayView()
{
	// Test creating view from FArray
	{
		FArray<int> Array;
		Array.PushBack(1);
		Array.PushBack(2);
		Array.PushBack(3);
		Array.PushBack(4);
		Array.PushBack(5);

		FArrayView<int> View(Array);

		if (View.GetNum() != 5)
			return 1;
		if (View[0] != 1)
			return 2;
		if (View[4] != 5)
			return 3;
	}

	// Test creating view from raw array
	{
		int RawArray[] = { 10, 20, 30, 40, 50 };
		FArrayView<int> View(RawArray, 5);

		if (View.GetNum() != 5)
			return 4;
		if (View[0] != 10)
			return 5;
		if (View[4] != 50)
			return 6;
	}

	// Test const view
	{
		const FArray<FString> Array = { FString("Hello"), FString("World"), FString("Test") };
		FArrayView<const FString> View(Array);

		if (View.GetNum() != 3)
			return 7;
		if (View[0] != "Hello")
			return 8;
		if (View[1] != "World")
			return 9;
		if (View[2] != "Test")
			return 10;
	}

	// Test iteration
	{
		FArray<uint32> Array;
		for (uint32 i = 0; i < 10; i++)
			Array.PushBack(i * 2);

		FArrayView<uint32> View(Array);

		uint32 Index = 0;
		for (const auto& Value : View)
		{
			if (Value != Index * 2)
				return 11;
			Index++;
		}

		if (Index != 10)
			return 12;
	}

	// Test empty view
	{
		FArrayView<int> EmptyView;

		if (EmptyView.GetNum() != 0)
			return 13;
		if (EmptyView.IsNonEmpty())
			return 14;
	}

	// Test modification through non-const view
	{
		FArray<int> Array;
		Array.PushBack(1);
		Array.PushBack(2);
		Array.PushBack(3);

		FArrayView<int> View(Array);
		View[0] = 10;
		View[1] = 20;
		View[2] = 30;

		if (Array[0] != 10)
			return 15;
		if (Array[1] != 20)
			return 16;
		if (Array[2] != 30)
			return 17;
	}

	// Test with complex types
	{
		FArray<FString> Array;
		Array.PushBack("First");
		Array.PushBack("Second");
		Array.PushBack("Third");

		FArrayView<FString> View(Array);

		if (View.GetNum() != 3)
			return 18;
		if (View[0] != "First")
			return 19;
		if (View[1] != "Second")
			return 20;
		if (View[2] != "Third")
			return 21;
	}

	return 0;
}
F_UNITTEST_REGISTER("FArrayView", FUnitTest_FArrayView);

