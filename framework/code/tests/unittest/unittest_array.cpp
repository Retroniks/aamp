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
			return __LINE__;

		Array0 = FMove(Array2);
		if (Array2.IsNonEmpty())
			return __LINE__;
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
				return __LINE__;
		}
	}

	// Test PushBack with move semantics
	{
		TArrayType<FString> Array;

		Array.PushBack(FString("First"));
		Array.PushBack(FString("Second"));
		Array.PushBack(FString("Third"));

		if (Array.GetNum() != 3)
			return __LINE__;
		if (Array[0] != "First")
			return __LINE__;
		if (Array[1] != "Second")
			return __LINE__;
		if (Array[2] != "Third")
			return __LINE__;
	}

	// Test InsertAt with move semantics
	{
		TArrayType<FString> Array;

		Array.PushBack(FString("First"));
		Array.PushBack(FString("Third"));
		Array.InsertAt(1, FString("Second"));

		if (Array.GetNum() != 3)
			return __LINE__;
		if (Array[0] != "First")
			return __LINE__;
		if (Array[1] != "Second")
			return __LINE__;
		if (Array[2] != "Third")
			return __LINE__;
	}

	// Test explicit move with PushBack
	{
		TArrayType<FString> Array;

		FString str1 = "Hello";
		FString str2 = "World";

		Array.PushBack(FMove(str1));
		Array.PushBack(FMove(str2));

		if (Array.GetNum() != 2)
			return __LINE__;
		if (Array[0] != "Hello")
			return __LINE__;
		if (Array[1] != "World")
			return __LINE__;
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
			return __LINE__;
		if (Array[0] != "First")
			return __LINE__;
		if (Array[1] != "Second")
			return __LINE__;
		if (Array[2] != "Third")
			return __LINE__;
	}

	// Test converting copy constructor FArray(const FArray<U>&)
	{
		struct LConvertible
		{
			int m_Value;
			operator int() const { return m_Value; }
		};

		// Empty source array
		{
			FArray<int> Src;
			FArray<float> Dst(Src);
			if (Dst.GetNum() != 0)
				return __LINE__;
			if (Dst.IsNonEmpty())
				return __LINE__;
		}

		// Single element int -> float
		{
			FArray<int> Src;
			Src.PushBack(7);

			FArray<float> Dst(Src);
			if (Dst.GetNum() != 1)
				return __LINE__;
			if (Dst[0] != 7.0f)
				return __LINE__;
		}

		// Multiple elements int -> float
		{
			FArray<int> Src;
			Src.PushBack(1);
			Src.PushBack(2);
			Src.PushBack(3);
			Src.PushBack(4);
			Src.PushBack(5);

			FArray<float> Dst(Src);
			if (Dst.GetNum() != 5)
				return __LINE__;
			if (Dst[0] != 1.0f)
				return __LINE__;
			if (Dst[1] != 2.0f)
				return __LINE__;
			if (Dst[2] != 3.0f)
				return __LINE__;
			if (Dst[3] != 4.0f)
				return __LINE__;
			if (Dst[4] != 5.0f)
				return __LINE__;
		}

		// float -> int (truncation)
		{
			FArray<float> Src;
			Src.PushBack(1.9f);
			Src.PushBack(2.1f);
			Src.PushBack(3.5f);

			FArray<int> Dst(Src);
			if (Dst.GetNum() != 3)
				return __LINE__;
			if (Dst[0] != 1)
				return __LINE__;
			if (Dst[1] != 2)
				return __LINE__;
			if (Dst[2] != 3)
				return __LINE__;
		}

		// Independence - modifying source after copy does not affect the copy
		{
			FArray<int> Src;
			Src.PushBack(10);
			Src.PushBack(20);
			Src.PushBack(30);

			FArray<float> Dst(Src);

			Src[0] = 99;
			Src[1] = 99;
			Src[2] = 99;

			if (Dst[0] != 10.0f)
				return __LINE__;
			if (Dst[1] != 20.0f)
				return __LINE__;
			if (Dst[2] != 30.0f)
				return __LINE__;
		}

		// Custom type with implicit conversion to int
		{
			FArray<LConvertible> Src;
			Src.PushBack(LConvertible{100});
			Src.PushBack(LConvertible{200});
			Src.PushBack(LConvertible{300});

			FArray<int> Dst(Src);
			if (Dst.GetNum() != 3)
				return __LINE__;
			if (Dst[0] != 100)
				return __LINE__;
			if (Dst[1] != 200)
				return __LINE__;
			if (Dst[2] != 300)
				return __LINE__;
		}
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
F_UNITTEST_REGISTER("FArray", nullptr, FUnitTest_FArray);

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
F_UNITTEST_REGISTER("FArrayInplace", nullptr, FUnitTest_FArrayInplace);

// ----------------------------------------------------------------
// Function:	FUnitTest_FArrayFind
// Description:	Tests value and predicate lookup
// ----------------------------------------------------------------
static int FUnitTest_FArrayFind()
{
	FArray<int> Array;
	int nCalls = 0;
	if (Array.Find([&nCalls](int) { nCalls++; return true; }).IsValid() || nCalls != 0)
		return __LINE__;
	if (Array.Find(4).IsValid())
		return __LINE__;

	Array = { 8, 4, 10, 4, 2 };
	const FArray<int>& Values = Array;
	const int aTargets[] = { 8, 4, 10, 2, 99 };
	const int aExpected[] = { 0, 1, 2, 4, -1 };
	for (int i = 0; i < F_ARRAY_LENGTH(aTargets); i++)
	{
		const int Target = aTargets[i];
		if (Values.Find([Target](const int& Value) { return Value == Target; }).GetValueOr(-1) != aExpected[i])
			return __LINE__;
		if (Values.Find(Target).GetValueOr(-1) != aExpected[i])
			return __LINE__;
	}

	// Stop at the first match
	if (Values.Find([&nCalls](int Value) { nCalls++; return Value == 4; }).GetValueOr(-1) != 1 || nCalls != 2)
		return __LINE__;

	// Values convertible to the element type still use value lookup
	const FArray<FString> Strings = { "First", "Second" };
	if (Strings.Find("Second").GetValueOr(-1) != 1 || Strings.Find("Missing").IsValid())
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FArrayFind", nullptr, FUnitTest_FArrayFind);

// ----------------------------------------------------------------
// Function:	FUnitTest_FArraySearch
// Description:	Tests BinarySearch and LowerBound
// ----------------------------------------------------------------
static int FUnitTest_FArraySearch()
{
	FArray<int> Array;
	uint iIndex = 99;

	// Empty array
	if (Array.LowerBound([](int Value) { return Value < 5; }).IsValid())
		return __LINE__;
	if (Array.BinarySearch(5, &iIndex) || iIndex != 0)
		return __LINE__;

	// Sorted with a duplicate
	Array.PushBack(2);
	Array.PushBack(4);
	Array.PushBack(4);
	Array.PushBack(8);
	Array.PushBack(10);

	// A bound before, on and between values, on the first of a duplicate and past the end
	const int aBounds[] = { 1, 2, 3, 4, 5, 8, 10, 11 };
	const int aExpected[] = { 0, 0, 1, 1, 3, 3, 4, -1 };
	for (int i = 0; i < 8; i++)
	{
		const int Bound = aBounds[i];
		if (Array.LowerBound([Bound](int Value) { return Value < Bound; }).GetValueOr(-1) != aExpected[i])
			return __LINE__;
	}

	// Found values give their index and missing values the index they would be inserted at
	if (!Array.BinarySearch(2, &iIndex) || iIndex != 0)
		return __LINE__;
	if (!Array.BinarySearch(4, &iIndex) || iIndex != 1)
		return __LINE__;
	if (!Array.BinarySearch(10, &iIndex) || iIndex != 4)
		return __LINE__;
	if (Array.BinarySearch(5, &iIndex) || iIndex != 3)
		return __LINE__;
	if (Array.BinarySearch(11, &iIndex) || iIndex != 5)
		return __LINE__;
	if (Array.BinarySearch(1, nullptr))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FArraySearch", nullptr, FUnitTest_FArraySearch);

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
			return __LINE__;
		if (View[0] != 1)
			return __LINE__;
		if (View[4] != 5)
			return __LINE__;
	}

	// Test creating view from raw array
	{
		int RawArray[] = { 10, 20, 30, 40, 50 };
		FArrayView<int> View(RawArray, 5);

		if (View.GetNum() != 5)
			return __LINE__;
		if (View[0] != 10)
			return __LINE__;
		if (View[4] != 50)
			return __LINE__;
	}

	// Test const view
	{
		const FArray<FString> Array = { FString("Hello"), FString("World"), FString("Test") };
		FArrayView<const FString> View(Array);

		if (View.GetNum() != 3)
			return __LINE__;
		if (View[0] != "Hello")
			return __LINE__;
		if (View[1] != "World")
			return __LINE__;
		if (View[2] != "Test")
			return __LINE__;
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
				return __LINE__;
			Index++;
		}

		if (Index != 10)
			return __LINE__;
	}

	// Test empty view
	{
		FArrayView<int> EmptyView;

		if (EmptyView.GetNum() != 0)
			return __LINE__;
		if (EmptyView.IsNonEmpty())
			return __LINE__;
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
			return __LINE__;
		if (Array[1] != 20)
			return __LINE__;
		if (Array[2] != 30)
			return __LINE__;
	}

	// Test with complex types
	{
		FArray<FString> Array;
		Array.PushBack("First");
		Array.PushBack("Second");
		Array.PushBack("Third");

		FArrayView<FString> View(Array);

		if (View.GetNum() != 3)
			return __LINE__;
		if (View[0] != "First")
			return __LINE__;
		if (View[1] != "Second")
			return __LINE__;
		if (View[2] != "Third")
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FArrayView", nullptr, FUnitTest_FArrayView);

