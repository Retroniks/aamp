// ----------------------------------------------------------------
// File: unittest_stringview.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/staticstring.h>
#include <framework/base/container/string.h>
#include <framework/base/container/stringview.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/hash/hash.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FStringView
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FStringView()
{
	// Test construction
	{
		const FStringView Empty;
		if (Empty.IsNonEmpty() || Empty.GetLength() != 0)
			return __LINE__;

		const char* pString = "Hello";
		const FStringView CharView(pString);
		if (CharView.GetLength() != 5 || CharView.GetPtr() != pString)
			return __LINE__;

		const FString String = "World";
		const FStringView StringView(String);
		if (StringView.GetLength() != String.GetLength() || StringView.GetPtr() != String.GetPtr())
			return __LINE__;

		const FStaticString StaticString = "Static";
		const FStringView StaticView(StaticString);
		if (StaticView.GetLength() != StaticString.GetLength() || StaticView.GetPtr() != StaticString.GetPtr())
			return __LINE__;
	}

	// Test access and iteration
	{
		const FStringView View("Hello");
		if (View.GetFirst() != 'H' || View.GetLast() != 'o')
			return __LINE__;
		if (View[1] != 'e' || !View.IsValidIndex(4) || View.IsValidIndex(5))
			return __LINE__;

		FString Copy;
		for (const char Char : View)
			Copy += Char;
		if (Copy != "Hello")
			return __LINE__;
	}

	// Test slicing
	{
		const char aString[] = { 'a', 'b', 'c', 'd', 'e' };
		const FStringView View(aString, F_ARRAY_LENGTH(aString));

		if (View.Slice(1, 3) != "bcd")
			return __LINE__;
		if (View.SliceFrom(2) != "cde")
			return __LINE__;
		if (View.SliceFirst(2) != "ab")
			return __LINE__;
		if (View.SliceLast(2) != "de")
			return __LINE__;
		if (View.SliceFrom(View.GetLength()).IsNonEmpty())
			return __LINE__;

		const FString Copy = View.Slice(1, 3).ToString();
		if (Copy != "bcd")
			return __LINE__;
	}

	// Test compatible comparisons
	{
		const FStringView View = "Hello";
		const FString String = "Hello";
		const FStaticString StaticString = "Hello";

		if (View != String || String != View)
			return __LINE__;
		if (View != StaticString || StaticString != View)
			return __LINE__;
		if (View != "Hello" || "Hello" != View)
			return __LINE__;
		if (!(View < "World") || !("World" > View))
			return __LINE__;
		if (View.Compare("Hello") != 0)
			return __LINE__;
		if (View.CompareCaseInsensitive("hELLo") != 0)
			return __LINE__;
	}

	// Test searches
	{
		const char aString[] = { 'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd' };
		const FStringView View(aString, F_ARRAY_LENGTH(aString));

		if (View.Find('W') != 6)
			return __LINE__;
		if (View.Find('o', 5) != 7)
			return __LINE__;
		if (View.Find('z') != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (View.Find("World") != 6)
			return __LINE__;
		if (View.Find("world") != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (View.FindCaseInsensitive("world") != 6)
			return __LINE__;
		if (View.FindReverse('l') != 9)
			return __LINE__;
		if (View.FindReverse('l', 8) != 3)
			return __LINE__;
	}

	// Test search edge cases
	{
		const FStringView Empty;
		if (Empty.Find("") != 0)
			return __LINE__;
		if (Empty.Find('a') != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (Empty.FindReverse('a') != F_STRING_INVALID_POSITION)
			return __LINE__;

		const FStringView View = "abc";
		if (View.Find("", 3) != 3)
			return __LINE__;
		if (View.Find("abcd") != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (View.Find('a', 3) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test hashing
	{
		const char aString0[] = { 'x', 'H', 'a', 's', 'h', 'y' };
		const char aString1[] = { 'H', 'a', 's', 'h' };
		const FStringView View0(aString0 + 1, 4);
		const FStringView View1(aString1, 4);

		if (FHash32(View0) != FHash32(View1) || FHash32(View0) != FHash32("Hash"))
			return __LINE__;
		if (FHash64(View0) != FHash64(View1) || FHash64(View0) != FHash64("Hash"))
			return __LINE__;

		FHashMap<FStringView, int> Map;
		Map.Insert(View0, 42);
		const auto It = Map.Find(View1);
		if (!It.IsValid() || *It != 42)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringView", nullptr, FUnitTest_FStringView);
