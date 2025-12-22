// ----------------------------------------------------------------
// File: unittest_serialize.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/array.h>
#include <framework/base/container/list.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/container/treemap.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/container/string.h>
#include <framework/base/container/serialize.h>
#include <framework/base/io/stream.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_SerializeArray
// Description: Test FArray serialization
// ----------------------------------------------------------------
static int FUnitTest_SerializeArray()
{
	// Test basic int array
	{
		FArray<int> Original;
		Original.PushBack(10);
		Original.PushBack(20);
		Original.PushBack(30);
		Original.PushBack(40);
		Original.PushBack(50);

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FArray<int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;
		for (int i = 0; i < Original.GetNum(); i++)
		{
			if (Deserialized[i] != Original[i])
				return __LINE__;
		}
	}

	// Test FString array
	{
		FArray<FString> Original;
		Original.PushBack("Hello");
		Original.PushBack("World");
		Original.PushBack("Serialization");
		Original.PushBack("Test");

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FArray<FString> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;
		for (int i = 0; i < Original.GetNum(); i++)
		{
			if (Deserialized[i] != Original[i])
				return __LINE__;
		}
	}

	// Test empty array
	{
		FArray<int> Original;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FArray<int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Serialize FArray", FUnitTest_SerializeArray);

// ----------------------------------------------------------------
// Function:	FUnitTest_SerializeList
// Description: Test FList serialization
// ----------------------------------------------------------------
static int FUnitTest_SerializeList()
{
	// Test basic int list
	{
		FList<int> Original;
		Original.PushBack(100);
		Original.PushBack(200);
		Original.PushBack(300);
		Original.PushBack(400);

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FList<int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetLength() != Original.GetLength())
			return __LINE__;

		auto OrigIt = Original.GetBegin();
		auto DesIt = Deserialized.GetBegin();
		while (OrigIt != Original.GetEnd())
		{
			if (*OrigIt != *DesIt)
				return __LINE__;
			++OrigIt;
			++DesIt;
		}
	}

	// Test FString list
	{
		FList<FString> Original;
		Original.PushBack("First");
		Original.PushBack("Second");
		Original.PushBack("Third");

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FList<FString> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetLength() != Original.GetLength())
			return __LINE__;

		auto OrigIt = Original.GetBegin();
		auto DesIt = Deserialized.GetBegin();
		while (OrigIt != Original.GetEnd())
		{
			if (*OrigIt != *DesIt)
				return __LINE__;
			++OrigIt;
			++DesIt;
		}
	}

	// Test empty list
	{
		FList<int> Original;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FList<int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetLength() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Serialize FList", FUnitTest_SerializeList);

// ----------------------------------------------------------------
// Function:	FUnitTest_SerializeFlatMap
// Description: Test FFlatMap serialization
// ----------------------------------------------------------------
static int FUnitTest_SerializeFlatMap()
{
	// Test basic int to string map
	{
		FFlatMap<int, FString> Original;
		Original[1] = "One";
		Original[2] = "Two";
		Original[3] = "Three";
		Original[4] = "Four";

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FFlatMap<int, FString> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;

		if (Deserialized[1] != "One")
			return __LINE__;
		if (Deserialized[2] != "Two")
			return __LINE__;
		if (Deserialized[3] != "Three")
			return __LINE__;
		if (Deserialized[4] != "Four")
			return __LINE__;
	}

	// Test string to int map
	{
		FFlatMap<FString, int> Original;
		Original[FString("Alpha")] = 10;
		Original[FString("Beta")] = 20;
		Original[FString("Gamma")] = 30;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FFlatMap<FString, int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;

		if (Deserialized[FString("Alpha")] != 10)
			return __LINE__;
		if (Deserialized[FString("Beta")] != 20)
			return __LINE__;
		if (Deserialized[FString("Gamma")] != 30)
			return __LINE__;
	}

	// Test empty map
	{
		FFlatMap<int, int> Original;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FFlatMap<int, int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Serialize FFlatMap", FUnitTest_SerializeFlatMap);

// ----------------------------------------------------------------
// Function:	FUnitTest_SerializeTreeMap
// Description: Test FTreeMap serialization
// ----------------------------------------------------------------
static int FUnitTest_SerializeTreeMap()
{
	// Test basic int to string map
	{
		FTreeMap<int, FString> Original;
		Original[5] = "Five";
		Original[3] = "Three";
		Original[7] = "Seven";
		Original[1] = "One";
		Original[9] = "Nine";

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FTreeMap<int, FString> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;

		if (Deserialized[1] != "One")
			return __LINE__;
		if (Deserialized[3] != "Three")
			return __LINE__;
		if (Deserialized[5] != "Five")
			return __LINE__;
		if (Deserialized[7] != "Seven")
			return __LINE__;
		if (Deserialized[9] != "Nine")
			return __LINE__;
	}

	// Test string to int map
	{
		FTreeMap<FString, int> Original;
		Original[FString("Zebra")] = 100;
		Original[FString("Apple")] = 200;
		Original[FString("Mango")] = 300;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FTreeMap<FString, int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;

		if (Deserialized[FString("Zebra")] != 100)
			return __LINE__;
		if (Deserialized[FString("Apple")] != 200)
			return __LINE__;
		if (Deserialized[FString("Mango")] != 300)
			return __LINE__;
	}

	// Test empty map
	{
		FTreeMap<int, int> Original;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FTreeMap<int, int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Serialize FTreeMap", FUnitTest_SerializeTreeMap);

// ----------------------------------------------------------------
// Function:	FUnitTest_SerializeHashMap
// Description: Test FHashMap serialization
// ----------------------------------------------------------------
static int FUnitTest_SerializeHashMap()
{
	// Test basic int to string map
	{
		FHashMap<int, FString> Original;
		Original[15] = "Fifteen";
		Original[25] = "TwentyFive";
		Original[35] = "ThirtyFive";
		Original[45] = "FortyFive";

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FHashMap<int, FString> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;

		if (Deserialized[15] != "Fifteen")
			return __LINE__;
		if (Deserialized[25] != "TwentyFive")
			return __LINE__;
		if (Deserialized[35] != "ThirtyFive")
			return __LINE__;
		if (Deserialized[45] != "FortyFive")
			return __LINE__;
	}

	// Test string to int map
	{
		FHashMap<FString, int> Original;
		Original[FString("Red")] = 255;
		Original[FString("Green")] = 128;
		Original[FString("Blue")] = 64;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FHashMap<FString, int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;

		if (Deserialized[FString("Red")] != 255)
			return __LINE__;
		if (Deserialized[FString("Green")] != 128)
			return __LINE__;
		if (Deserialized[FString("Blue")] != 64)
			return __LINE__;
	}

	// Test empty map
	{
		FHashMap<int, int> Original;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FHashMap<int, int> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Serialize FHashMap", FUnitTest_SerializeHashMap);

// ----------------------------------------------------------------
// Function:	FUnitTest_SerializeNested
// Description: Test nested container serialization
// ----------------------------------------------------------------
static int FUnitTest_SerializeNested()
{
	// Test array of maps
	{
		FArray<FFlatMap<int, FString>> Original;

		FFlatMap<int, FString> Map1;
		Map1[1] = "One";
		Map1[2] = "Two";
		Original.PushBack(Map1);

		FFlatMap<int, FString> Map2;
		Map2[10] = "Ten";
		Map2[20] = "Twenty";
		Original.PushBack(Map2);

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FArray<FFlatMap<int, FString>> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;
		if (Deserialized[0].GetNum() != 2)
			return __LINE__;
		if (Deserialized[0][1] != "One")
			return __LINE__;
		if (Deserialized[0][2] != "Two")
			return __LINE__;
		if (Deserialized[1][10] != "Ten")
			return __LINE__;
		if (Deserialized[1][20] != "Twenty")
			return __LINE__;
	}

	// Test map of arrays
	{
		FTreeMap<FString, FArray<int>> Original;

		FArray<int> Arr1;
		Arr1.PushBack(1);
		Arr1.PushBack(2);
		Arr1.PushBack(3);
		Original[FString("First")] = Arr1;

		FArray<int> Arr2;
		Arr2.PushBack(10);
		Arr2.PushBack(20);
		Original[FString("Second")] = Arr2;

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FTreeMap<FString, FArray<int>> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetNum() != Original.GetNum())
			return __LINE__;
		if (Deserialized[FString("First")].GetNum() != 3)
			return __LINE__;
		if (Deserialized[FString("First")][0] != 1)
			return __LINE__;
		if (Deserialized[FString("First")][1] != 2)
			return __LINE__;
		if (Deserialized[FString("First")][2] != 3)
			return __LINE__;
		if (Deserialized[FString("Second")].GetNum() != 2)
			return __LINE__;
		if (Deserialized[FString("Second")][0] != 10)
			return __LINE__;
		if (Deserialized[FString("Second")][1] != 20)
			return __LINE__;
	}

	// Test list of lists
	{
		FList<FList<int>> Original;

		FList<int> Inner1;
		Inner1.PushBack(100);
		Inner1.PushBack(200);
		Original.PushBack(Inner1);

		FList<int> Inner2;
		Inner2.PushBack(300);
		Inner2.PushBack(400);
		Inner2.PushBack(500);
		Original.PushBack(Inner2);

		FMemoryWriter Writer;
		Writer << Original;

		FMemoryReader Reader(const_cast<uint8*>(Writer.GetPtr()), (int)Writer.GetSize(), "");
		FList<FList<int>> Deserialized;
		Reader >> Deserialized;

		if (Deserialized.GetLength() != Original.GetLength())
			return __LINE__;

		auto OrigOuter = Original.GetBegin();
		auto DesOuter = Deserialized.GetBegin();

		// Check first inner list
		if ((*DesOuter).GetLength() != (*OrigOuter).GetLength())
			return __LINE__;
		auto OrigInner1 = (*OrigOuter).GetBegin();
		(void)OrigInner1;
		auto DesInner1 = (*DesOuter).GetBegin();
		if (*DesInner1 != 100)
			return __LINE__;
		++DesInner1;
		if (*DesInner1 != 200)
			return __LINE__;

		// Check second inner list
		++OrigOuter;
		++DesOuter;
		if ((*DesOuter).GetLength() != (*OrigOuter).GetLength())
			return __LINE__;
		auto DesInner2 = (*DesOuter).GetBegin();
		if (*DesInner2 != 300)
			return __LINE__;
		++DesInner2;
		if (*DesInner2 != 400)
			return __LINE__;
		++DesInner2;
		if (*DesInner2 != 500)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Serialize Nested Containers", FUnitTest_SerializeNested);
