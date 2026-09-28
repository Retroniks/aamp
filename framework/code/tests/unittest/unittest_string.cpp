// ----------------------------------------------------------------
// File: unittest_string.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/random/random.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FString
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FString()
{
	// Test move semantics
	{
		// Make random string
		FString Str;
		{
			const int Length = 1024;

			FRandom Random;
			Str.SetLength(Length);
			for (int i = 0; i < Length; i++)
				Str[i] = (char)(' ' + Random.RandomUInt32() % 95);
		}

		// Copy
		FString Str2 = Str;
		if (Str.IsEmpty())
			return __LINE__;

		// Move construct
		FString Str3 = FMove(Str);
		if (Str.IsNonEmpty())
			return __LINE__;

		// Move assign
		Str2 = FMove(Str3);
		if (Str3.IsNonEmpty())
			return __LINE__;
	}

	// Test basic operations
	{
		FString Str = "Hello World";
		if (Str.GetLength() != 11)
			return __LINE__;
		if (Str[0] != 'H' || Str[10] != 'd')
			return __LINE__;
		if (Str.IsEmpty())
			return __LINE__;

		Str.Clear();
		if (Str.IsNonEmpty())
			return __LINE__;
	}

	// Test concatenation
	{
		FString Str1 = "Hello";
		FString Str2 = " World";
		FString Str3 = Str1 + Str2;
		if (Str3 != "Hello World")
			return __LINE__;

		Str1 += Str2;
		if (Str1 != "Hello World")
			return __LINE__;

		Str1 += '!';
		if (Str1 != "Hello World!")
			return __LINE__;
	}

	// Test comparison
	{
		FString Str1 = "abc";
		FString Str2 = "abc";
		FString Str3 = "def";

		if (!(Str1 == Str2))
			return __LINE__;
		if (Str1 != Str2)
			return __LINE__;
		if (!(Str1 < Str3))
			return __LINE__;
		if (!(Str3 > Str1))
			return __LINE__;
		if (Str1.Compare(Str2) != 0)
			return __LINE__;
	}

	// Test case insensitive comparison
	{
		FString Str1 = "Hello";
		FString Str2 = "hello";
		if (Str1.CompareCaseInsensitive(Str2) != 0)
			return __LINE__;
	}

	// Test case conversion
	{
		FString Str = "Hello World";
		Str.MakeLowerCase();
		if (Str != "hello world")
			return __LINE__;

		Str.MakeUpperCase();
		if (Str != "HELLO WORLD")
			return __LINE__;

		FString Lower = FString("TeSt").GetLowerCase();
		if (Lower != "test")
			return __LINE__;

		FString Upper = FString("TeSt").GetUpperCase();
		if (Upper != "TEST")
			return __LINE__;
	}

	// Test trimming
	{
		FString Str = "  Hello World  ";
		Str.Trim();
		if (Str != "Hello World")
			return __LINE__;

		Str = "Test   ";
		Str.TrimTrailing();
		if (Str != "Test")
			return __LINE__;
	}

	// Test insertion and removal
	{
		FString Str = "Hello World";
		Str.InsertAt(5, '!');
		if (Str != "Hello! World")
			return __LINE__;

		Str.InsertAt(6, FString(" Beautiful"));
		if (Str != "Hello! Beautiful World")
			return __LINE__;

		Str.RemoveAt(5);
		if (Str != "Hello Beautiful World")
			return __LINE__;

		Str.RemoveRange(5, 15);
		if (Str != "Hello World")
			return __LINE__;

		Str.PopBack();
		if (Str != "Hello Worl")
			return __LINE__;

		Str.PopBack(4);
		if (Str != "Hello ")
			return __LINE__;
	}

	// Test find operations
	{
		FString Str = "Hello World Hello";

		if (Str.Find('W') != 6)
			return __LINE__;
		if (Str.Find('Z') != F_STRING_INVALID_POSITION)
			return __LINE__;

		if (Str.Find(FString("World")) != 6)
			return __LINE__;
		if (Str.Find(FString("Hello"), 1) != 12)
			return __LINE__;
		if (Str.Find(FString("Missing")) != F_STRING_INVALID_POSITION)
			return __LINE__;

		if (Str.FindReverse('o') != 16)
			return __LINE__;
		if (Str.FindReverse('Z') != F_STRING_INVALID_POSITION)
			return __LINE__;

		FString Str2 = "HeLLo WoRLd";
		if (Str2.FindCaseInsensitive(FString("world")) != 6)
			return __LINE__;
	}

	// Test Find(char) edge cases
	{
		// Empty string - should return not-found without asserting
		FString Empty;
		if (Empty.Find('a', 0) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// iStart at end of string - should return not-found without asserting
		FString Str = "abc";
		if (Str.Find('a', 3) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// iStart at last valid position
		if (Str.Find('c', 2) != 2)
			return __LINE__;
		if (Str.Find('a', 2) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Find first character
		if (Str.Find('a', 0) != 0)
			return __LINE__;

		// Single character string
		FString Single = "x";
		if (Single.Find('x', 0) != 0)
			return __LINE__;
		if (Single.Find('y', 0) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (Single.Find('x', 1) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Repeated characters - should find first from iStart
		FString Repeated = "aaaa";
		if (Repeated.Find('a', 0) != 0)
			return __LINE__;
		if (Repeated.Find('a', 2) != 2)
			return __LINE__;
		if (Repeated.Find('a', 4) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test Find(FString) edge cases
	{
		// Empty string searched in empty string
		FString Empty;
		if (Empty.Find(FString("")) != 0)
			return __LINE__;

		// Empty substring in non-empty string
		FString Str = "abc";
		if (Str.Find(FString("")) != 0)
			return __LINE__;
		if (Str.Find(FString(""), 2) != 2)
			return __LINE__;
		if (Str.Find(FString(""), 3) != 3)
			return __LINE__;

		// Substring longer than string
		if (Str.Find(FString("abcdef")) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Substring same length as string
		if (Str.Find(FString("abc")) != 0)
			return __LINE__;
		if (Str.Find(FString("abd")) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Find at very end
		FString Str2 = "xxyz";
		if (Str2.Find(FString("yz")) != 2)
			return __LINE__;

		// Partial match then full match
		FString Str3 = "aab";
		if (Str3.Find(FString("ab")) != 1)
			return __LINE__;

		// iStart past possible match position
		FString Str4 = "Hello";
		if (Str4.Find(FString("Hello"), 1) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Search non-empty substring in empty string
		if (Empty.Find(FString("a")) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// iStart at end of string
		if (Str.Find(FString("a"), 3) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test FindCaseInsensitive edge cases
	{
		// Empty string
		FString Empty;
		if (Empty.Find(FString("")) != 0)
			return __LINE__;

		// Mixed case match at boundaries
		FString Str = "AbCdEf";
		if (Str.FindCaseInsensitive(FString("abcdef")) != 0)
			return __LINE__;
		if (Str.FindCaseInsensitive(FString("ef")) != 4)
			return __LINE__;
		if (Str.FindCaseInsensitive(FString("EF"), 4) != 4)
			return __LINE__;

		// Substring longer than string
		if (Str.FindCaseInsensitive(FString("abcdefgh")) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// iStart at end of string
		if (Str.FindCaseInsensitive(FString("a"), 6) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test FindReverse edge cases
	{
		// Empty string with default iStart (-1) - should return not-found without asserting
		FString Empty;
		if (Empty.FindReverse('a') != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Empty string with explicit iStart
		if (Empty.FindReverse('a', -1) != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Single character string
		FString Single = "x";
		if (Single.FindReverse('x') != 0)
			return __LINE__;
		if (Single.FindReverse('y') != F_STRING_INVALID_POSITION)
			return __LINE__;

		// FindReverse with explicit start position
		FString Str = "abcabc";
		if (Str.FindReverse('a') != 3)
			return __LINE__;
		if (Str.FindReverse('a', 2) != 0)
			return __LINE__;
		if (Str.FindReverse('a', 0) != 0)
			return __LINE__;
		if (Str.FindReverse('c', 4) != 2)
			return __LINE__;

		// Find first character from the end
		if (Str.FindReverse('a', 5) != 3)
			return __LINE__;

		// Character not present
		if (Str.FindReverse('z') != F_STRING_INVALID_POSITION)
			return __LINE__;

		// FindReverse at position 0 where char is not at 0
		FString Str2 = "ba";
		if (Str2.FindReverse('a', 0) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (Str2.FindReverse('b', 0) != 0)
			return __LINE__;
	}

	// Test Find(char) simulating CreateDirectoriesOnDisk pattern
	{
		// Path ending with separator - the pattern from CreateDirectoriesOnDisk
		FString Path = "dir1/dir2/";
		int iPosition = -1;
		int nSlashes = 0;
		while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
		{
			nSlashes++;
		}
		if (nSlashes != 2)
			return __LINE__;

		// Path without trailing separator
		Path = "dir1/dir2/file.txt";
		iPosition = -1;
		nSlashes = 0;
		while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
		{
			nSlashes++;
		}
		if (nSlashes != 2)
			return __LINE__;

		// Path with leading separator
		Path = "/dir1/dir2";
		iPosition = -1;
		nSlashes = 0;
		while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
		{
			nSlashes++;
		}
		if (nSlashes != 2)
			return __LINE__;

		// Path with no separator
		Path = "filename";
		iPosition = -1;
		nSlashes = 0;
		while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
		{
			nSlashes++;
		}
		if (nSlashes != 0)
			return __LINE__;

		// Empty path
		Path = "";
		iPosition = -1;
		nSlashes = 0;
		while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
		{
			nSlashes++;
		}
		if (nSlashes != 0)
			return __LINE__;

		// Single separator
		Path = "/";
		iPosition = -1;
		nSlashes = 0;
		while ((iPosition = Path.Find('/', iPosition + 1)) != F_STRING_INVALID_POSITION)
		{
			nSlashes++;
		}
		if (nSlashes != 1)
			return __LINE__;
	}

	// Test replace operations
	{
		FString Str = "Hello World";
		Str.Replace('o', '0');
		if (Str != "Hell0 W0rld")
			return __LINE__;

		Str = "Hello World Hello";
		Str.Replace(FString("Hello"), FString("Goodbye"));
		if (Str != "Goodbye World Goodbye")
			return __LINE__;

		Str = "Hello";
		if (Str.Replace(FString("World"), FString("Goodbye")))
			return __LINE__;
		if (Str != "Hello")
			return __LINE__;

		Str = "aaXaa";
		if (!Str.Replace(FString("a"), FString("")))
			return __LINE__;
		if (Str != "X" || Str.GetLength() != 1)
			return __LINE__;

		// Replacement containing the searched string is not replaced again
		Str = "\n\nA\n";
		Str.Replace(FString("\n"), FString("\n  "));
		if (Str != "\n  \n  A\n  ")
			return __LINE__;

		// Grow past the inplace capacity
		Str.Clear();
		for (int i = 0; i < 1000; i++)
			Str += "ab";
		Str.Replace(FString("b"), FString("xyz"));
		if (Str.GetLength() != 4000 || !Str.BeginsWith(FString("axyzaxyz"), true) || !Str.EndsWith(FString("axyz"), true))
			return __LINE__;
	}

	// Test substring operations
	{
		FString Str = "Hello World";
		FString Sub = Str.GetSubstring(0, 5);
		if (Sub != "Hello")
			return __LINE__;

		Sub = Str.GetSubstring(6);
		if (Sub != "World")
			return __LINE__;

		if (!Str.BeginsWith(FString("Hello"), true))
			return __LINE__;
		if (!Str.BeginsWith(FString("hello"), false))
			return __LINE__;
		if (Str.BeginsWith(FString("World"), true))
			return __LINE__;

		if (!Str.EndsWith(FString("World"), true))
			return __LINE__;
		if (!Str.EndsWith(FString("world"), false))
			return __LINE__;
		if (Str.EndsWith(FString("Hello"), true))
			return __LINE__;
	}

	// Test split operations
	{
		FString Str = "one,two,three,four";
		FArray<FString> Parts;
		Str.Split(Parts, ',');
		if (Parts.GetNum() != 4)
			return __LINE__;
		if (Parts[0] != "one" || Parts[1] != "two" || Parts[2] != "three" || Parts[3] != "four")
			return __LINE__;
	}

	// Test GetSubstringBySeparator
	{
		FString Str = "one/two/three";
		FString Sub;
		int iStart = 0;

		if (!Str.GetSubstringBySeparator(iStart, '/', Sub))
			return __LINE__;
		if (Sub != "one")
			return __LINE__;

		if (!Str.GetSubstringBySeparator(iStart, '/', Sub))
			return __LINE__;
		if (Sub != "two")
			return __LINE__;

		if (!Str.GetSubstringBySeparator(iStart, '/', Sub))
			return __LINE__;
		if (Sub != "three")
			return __LINE__;

		if (Str.GetSubstringBySeparator(iStart, '/', Sub))
			return __LINE__;
	}

	// Test RemoveAll
	{
		FString Str = "Hello World";
		Str.RemoveAll('o');
		if (Str != "Hell Wrld")
			return __LINE__;
	}

	// Test parsing
	{
		FString Str = "123";
		if (Str.ParseInt32() != 123)
			return __LINE__;

		Str = "-456";
		if (Str.ParseInt32() != -456)
			return __LINE__;

		Str = "123456789012345";
		if (Str.ParseInt64() != 123456789012345LL)
			return __LINE__;

		Str = "3.14159";
		float32 f = Str.ParseFloat32();
		if (f < 3.14f || f > 3.15f)
			return __LINE__;

		Str = "true";
		if (!Str.ParseBool())
			return __LINE__;

		Str = "false";
		if (Str.ParseBool())
			return __LINE__;
	}

	// Test format
	{
		FString Str;
		Str.Format("Number: %d, Float: %.2f, String: %s", 42, 3.14f, "test");
		if (Str.Find(FString("42")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (Str.Find(FString("3.14")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (Str.Find(FString("test")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test first/last accessors
	{
		FString Str = "Hello";
		if (Str.GetFirst() != 'H')
			return __LINE__;
		if (Str.GetLast() != 'o')
			return __LINE__;

		Str.GetFirst() = 'h';
		Str.GetLast() = 'O';
		if (Str != "hellO")
			return __LINE__;
	}

	// Test IsValidIndex
	{
		FString Str = "Test";
		if (!Str.IsValidIndex(0) || !Str.IsValidIndex(3))
			return __LINE__;
		if (Str.IsValidIndex(-1) || Str.IsValidIndex(4))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FString", nullptr, FUnitTest_FString);
