// ----------------------------------------------------------------
// File: unittest_array.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/random/random.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/container/propertymap.h>
#include "unittester.h"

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
// Description: N/A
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

	return 0;
}

template <typename T>
using FArrayInplace2 = FArrayInplace<T, 2, true>;

// ----------------------------------------------------------------
// Function:	FUnitTest_FArray
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FArray()
{
	// Test FArray
	{
		const int Result = TestArray<FArray>();
		if (Result != 0)
			return Result;
	}

	// Test FArrayInplace1
	{
		const int Result = TestArray<FArrayInplace2>();
		if (Result != 0)
			return Result + 10;
	}

	return 0;
}
F_UNITTEST_REGISTER("FArray", FUnitTest_FArray);

// ----------------------------------------------------------------
// Function:	FUnitTest_FPropertyMap
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FPropertyMap()
{
	FPropertyMapStringKey::LValue* pArrayValues = new FPropertyMapStringKey::LValue [2];
	pArrayValues[0] = FPropertyMapStringKey::LValue();
	pArrayValues[1] = FPropertyMapStringKey::LValue();

	FPropertyMapStringKey PropertyMap0;
	PropertyMap0.SetPropertyValue("String", "Hello World");
	PropertyMap0.SetPropertyValue("Int", 123);
	PropertyMap0.SetPropertyValue("Float", 456.7f);
	PropertyMap0.SetPropertyValue("Vec2", vec2(1,2));
	PropertyMap0.SetPropertyValue("Vec3", vec3(1,2,3));
	PropertyMap0.SetPropertyValue("Vec4", vec4(1,2,3,4));
	PropertyMap0.SetArray("Array", pArrayValues, 2);

	FPropertyMapStringKey PropertyMap1 = PropertyMap0;
	PropertyMap1.SetMap("Map0", PropertyMap0);
	PropertyMap1.SetMap("Map1", PropertyMap0);
	PropertyMap1 = FPropertyMapStringKey(PropertyMap0);
	PropertyMap0 = FPropertyMapStringKey(PropertyMap0);

	return 0;
}
F_UNITTEST_REGISTER("FPropertyMap", FUnitTest_FPropertyMap);
