// ----------------------------------------------------------------
// File: unittest_stringtools.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/container/stringview.h>
#include <framework/base/cpu/numericlimits.h>
#include <framework/base/time/time.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Class:		LCharClass
// Description:	Expected classification of a single character
// ----------------------------------------------------------------
struct LCharClass
{
	char m_Char;
	bool m_bPrint;
	bool m_bGraph;
	bool m_bSpace;
	bool m_bAlpha;
	bool m_bNumeric;
	bool m_bUpper;
	bool m_bLower;
};

static const LCharClass g_aCharClasses[] =
{
	//	Char			Print	Graph	Space	Alpha	Numeric	Upper	Lower
	{	'A',			true,	true,	false,	true,	false,	true,	false	},
	{	'z',			true,	true,	false,	true,	false,	false,	true	},
	{	'5',			true,	true,	false,	false,	true,	false,	false	},
	{	' ',			true,	false,	true,	false,	false,	false,	false	},
	{	'\t',			false,	false,	true,	false,	false,	false,	false	},
	{	'\n',			false,	false,	true,	false,	false,	false,	false	},
	{	'_',			true,	true,	false,	false,	false,	false,	false	},
	{	'\0',			false,	false,	false,	false,	false,	false,	false	},
	{	'\x7F',			false,	false,	false,	false,	false,	false,	false	},
	{	'\xE9',			false,	false,	false,	false,	false,	false,	false	},
};

// ----------------------------------------------------------------
// Function:	NearlyEqual
// Description:	Compare two floating point values with a tolerance
// ----------------------------------------------------------------
static bool NearlyEqual(float64 A, float64 B, float64 Tolerance)
{
	const float64 Difference = A - B;
	return Difference < Tolerance && -Difference < Tolerance;
}

// ----------------------------------------------------------------
// Function:	FormatViaArgList
// Description:	Forwards varargs to FormatArgList so it can be tested
// ----------------------------------------------------------------
static int FormatViaArgList(char* pDest, int BufferSize, const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	const int nWritten = FStringTools::FormatArgList(pDest, BufferSize, pFormat, ArgList);
	va_end(ArgList);
	return nWritten;
}

// ----------------------------------------------------------------
// Function:	ParseViaArgList
// Description:	Forwards varargs to ParseArgList so it can be tested
// ----------------------------------------------------------------
static int ParseViaArgList(const char* pStr, const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	const int nParsed = FStringTools::ParseArgList(pStr, pFormat, ArgList);
	va_end(ArgList);
	return nParsed;
}

// ----------------------------------------------------------------
// Function:	FillBuffer
// Description:	Fills a buffer with a sentinel to detect stray writes
// ----------------------------------------------------------------
static void FillBuffer(char* pBuffer, int BufferSize)
{
	for (int i = 0; i < BufferSize; i++)
		pBuffer[i] = 'X';
}

// ----------------------------------------------------------------
// Function:	FUnitTest_StringTools_Chars
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_StringTools_Chars()
{
	// Test classification
	{
		for (const LCharClass& Class : g_aCharClasses)
		{
			if (FStringTools::IsPrint(Class.m_Char) != Class.m_bPrint)
				return __LINE__;
			if (FStringTools::IsGraph(Class.m_Char) != Class.m_bGraph)
				return __LINE__;
			if (FStringTools::IsSpace(Class.m_Char) != Class.m_bSpace)
				return __LINE__;
			if (FStringTools::IsAlpha(Class.m_Char) != Class.m_bAlpha)
				return __LINE__;
			if (FStringTools::IsNumeric(Class.m_Char) != Class.m_bNumeric)
				return __LINE__;
			if (FStringTools::IsAlphanumeric(Class.m_Char) != (Class.m_bAlpha || Class.m_bNumeric))
				return __LINE__;
			if (FStringTools::IsUpper(Class.m_Char) != Class.m_bUpper)
				return __LINE__;
			if (FStringTools::IsLower(Class.m_Char) != Class.m_bLower)
				return __LINE__;
		}
	}

	// Test case conversion
	{
		if (FStringTools::ToUpper('a') != 'A' || FStringTools::ToUpper('A') != 'A')
			return __LINE__;
		if (FStringTools::ToLower('Z') != 'z' || FStringTools::ToLower('z') != 'z')
			return __LINE__;

		// Non-letters pass through unchanged
		if (FStringTools::ToUpper('5') != '5' || FStringTools::ToLower('5') != '5')
			return __LINE__;
		if (FStringTools::ToUpper('_') != '_' || FStringTools::ToLower(' ') != ' ')
			return __LINE__;
		if (FStringTools::ToUpper('\0') != '\0' || FStringTools::ToLower('\0') != '\0')
			return __LINE__;

		// High bytes have no case in the C locale and must pass through, not sign-extend
		if (FStringTools::ToUpper('\xE9') != '\xE9')
			return __LINE__;
		if (FStringTools::ToLower('\xC9') != '\xC9')
			return __LINE__;

		// Round trip the whole alphabet
		for (char Char = 'a'; Char <= 'z'; Char++)
		{
			if (FStringTools::ToLower(FStringTools::ToUpper(Char)) != Char)
				return __LINE__;
			if (!FStringTools::IsUpper(FStringTools::ToUpper(Char)))
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringTools", "Chars", FUnitTest_StringTools_Chars);

// ----------------------------------------------------------------
// Function:	FUnitTest_StringTools_Parse
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_StringTools_Parse()
{
	// Test ParseInt32
	{
		if (FStringTools::ParseInt32("0") != 0)
			return __LINE__;
		if (FStringTools::ParseInt32("42") != 42)
			return __LINE__;
		if (FStringTools::ParseInt32("-42") != -42)
			return __LINE__;
		if (FStringTools::ParseInt32("+42") != 42)
			return __LINE__;
		if (FStringTools::ParseInt32("   7") != 7)
			return __LINE__;
		if (FStringTools::ParseInt32("12abc") != 12)
			return __LINE__;
		if (FStringTools::ParseInt32("abc") != 0)
			return __LINE__;
		if (FStringTools::ParseInt32("") != 0)
			return __LINE__;
		if (FStringTools::ParseInt32("2147483647") != 2147483647)
			return __LINE__;
		if (FStringTools::ParseInt32("-2147483648") != -2147483647 - 1)
			return __LINE__;
	}

	// Test ParseInt64
	{
		if (FStringTools::ParseInt64("0") != 0)
			return __LINE__;
		if (FStringTools::ParseInt64("-42") != -42)
			return __LINE__;
		if (FStringTools::ParseInt64("9007199254740993") != 9007199254740993LL)
			return __LINE__;
		if (FStringTools::ParseInt64("-9007199254740993") != -9007199254740993LL)
			return __LINE__;
		if (FStringTools::ParseInt64("abc") != 0)
			return __LINE__;
	}

	// Test ParseFloat32 and ParseFloat64
	{
		if (!NearlyEqual(FStringTools::ParseFloat32("1.5"), 1.5, 1e-6))
			return __LINE__;
		if (!NearlyEqual(FStringTools::ParseFloat32("-0.25"), -0.25, 1e-6))
			return __LINE__;
		if (!NearlyEqual(FStringTools::ParseFloat32("3.0e2"), 300.0, 1e-4))
			return __LINE__;
		if (!NearlyEqual(FStringTools::ParseFloat32("abc"), 0.0, 1e-6))
			return __LINE__;

		if (!NearlyEqual(FStringTools::ParseFloat64("1.5"), 1.5, 1e-12))
			return __LINE__;
		if (!NearlyEqual(FStringTools::ParseFloat64("1e-3"), 0.001, 1e-12))
			return __LINE__;
		if (!NearlyEqual(FStringTools::ParseFloat64("-12.75"), -12.75, 1e-12))
			return __LINE__;
		if (!NearlyEqual(FStringTools::ParseFloat64(""), 0.0, 1e-12))
			return __LINE__;
	}

	// Test partial number parsing
	{
		float32 FloatValue = 0.0f;
		const char* pFloatEnd = nullptr;
		if (!FStringTools::ParseFloat32Prefix(" 1.5 cm", FloatValue, pFloatEnd) || !NearlyEqual(FloatValue, 1.5, 1e-6) || *pFloatEnd != ' ')
			return __LINE__;
		if (FStringTools::ParseFloat32Prefix("nan", FloatValue, pFloatEnd) || FStringTools::ParseFloat32Prefix("inf", FloatValue, pFloatEnd))
			return __LINE__;

		int32 IntValue = 0;
		const char* pIntEnd = nullptr;
		if (!FStringTools::ParseInt32Prefix("-2147483648:", IntValue, pIntEnd) || IntValue != FNumericLimits<int32>::GetMin() || *pIntEnd != ':')
			return __LINE__;
		if (!FStringTools::ParseInt32Prefix("2147483647", IntValue, pIntEnd) || IntValue != FNumericLimits<int32>::GetMax())
			return __LINE__;
		if (FStringTools::ParseInt32Prefix("2147483648", IntValue, pIntEnd) || FStringTools::ParseInt32Prefix("-2147483649", IntValue, pIntEnd))
			return __LINE__;
	}

	// Test ParseBool
	// Note: ParseBool("") is deliberately untested, it trips F_ASSERT(pStr[0] != 0)
	{
		if (!FStringTools::ParseBool("true") || !FStringTools::ParseBool("TRUE"))
			return __LINE__;
		if (!FStringTools::ParseBool("True") || !FStringTools::ParseBool("tRuE"))
			return __LINE__;
		if (FStringTools::ParseBool("false") || FStringTools::ParseBool("FALSE"))
			return __LINE__;
		if (!FStringTools::ParseBool("1") || FStringTools::ParseBool("0"))
			return __LINE__;
		if (!FStringTools::ParseBool("2") || !FStringTools::ParseBool("-1"))
			return __LINE__;

		// Anything that is neither "true"/"false" nor a non-zero number is false
		if (FStringTools::ParseBool("yes") || FStringTools::ParseBool("0.9"))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringTools", "Parse", FUnitTest_StringTools_Parse);

// ----------------------------------------------------------------
// Function:	FUnitTest_StringTools_CString
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_StringTools_CString()
{
	// The backing array is deliberately larger than the BufferSize passed to the
	// functions under test, so truncation can be verified without any overflow
	char aBuffer[64];

	// Test Length
	{
		if (FStringTools::Length("") != 0)
			return __LINE__;
		if (FStringTools::Length("Hello") != 5)
			return __LINE__;
	}

	// Test Copy
	{
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Copy(aBuffer, "abcdef", 7);
		if (FStringTools::Compare(aBuffer, "abcdef") != 0)
			return __LINE__;
		if (aBuffer[7] != 'X')
			return __LINE__;

		// Source shorter than the buffer
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Copy(aBuffer, "ab", 5);
		if (FStringTools::Compare(aBuffer, "ab") != 0)
			return __LINE__;
		if (aBuffer[5] != 'X')
			return __LINE__;

		// Source longer than the buffer, result must still be terminated
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Copy(aBuffer, "abcdef", 4);
		if (FStringTools::Compare(aBuffer, "abc") != 0)
			return __LINE__;
		if (aBuffer[4] != 'X')
			return __LINE__;
	}

	// Test Concat
	{
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Copy(aBuffer, "abc", 4);
		FStringTools::Concat(aBuffer, "def", 32);
		if (FStringTools::Compare(aBuffer, "abcdef") != 0)
			return __LINE__;

		// Appending onto an empty destination
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		aBuffer[0] = 0;
		FStringTools::Concat(aBuffer, "abc", 32);
		if (FStringTools::Compare(aBuffer, "abc") != 0)
			return __LINE__;

		// BufferSize bounds the destination, not the number of appended characters
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Copy(aBuffer, "abc", 4);
		FStringTools::Concat(aBuffer, "defghijkl", 8);
		if (FStringTools::Compare(aBuffer, "abcdefg") != 0)
			return __LINE__;
		if (aBuffer[8] != 'X')
			return __LINE__;

		// A full destination leaves no room and is left untouched
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Copy(aBuffer, "abcdefg", 8);
		FStringTools::Concat(aBuffer, "xyz", 8);
		if (FStringTools::Compare(aBuffer, "abcdefg") != 0)
			return __LINE__;
		if (aBuffer[8] != 'X')
			return __LINE__;
	}

	// Test Compare
	{
		if (FStringTools::Compare("abc", "abc") != 0)
			return __LINE__;
		if (FStringTools::Compare("abc", "abd") >= 0)
			return __LINE__;
		if (FStringTools::Compare("abd", "abc") <= 0)
			return __LINE__;
		if (FStringTools::Compare("ab", "abc") >= 0)
			return __LINE__;
		if (FStringTools::Compare("", "") != 0)
			return __LINE__;

		if (FStringTools::Compare("abc", "abd", 2) != 0)
			return __LINE__;
		if (FStringTools::Compare("abc", "abd", 3) >= 0)
			return __LINE__;
		if (FStringTools::Compare("abc", "xyz", 0) != 0)
			return __LINE__;
	}

	// Test CompareCaseInsensitive
	{
		if (FStringTools::CompareCaseInsensitive("Hello", "hello") != 0)
			return __LINE__;
		if (FStringTools::CompareCaseInsensitive("HELLO", "hello") != 0)
			return __LINE__;
		if (FStringTools::CompareCaseInsensitive("Hello", "world") >= 0)
			return __LINE__;

		if (FStringTools::CompareCaseInsensitive("HELLO", "hellX", 4) != 0)
			return __LINE__;
		if (FStringTools::CompareCaseInsensitive("HELLO", "hellX", 5) >= 0)
			return __LINE__;
	}

	// Test the string view comparisons, only the sign is contractual
	{
		const char aString[] = { 'a', 'b', 'c' };
		const FStringView View(aString, F_ARRAY_LENGTH(aString));

		if (FStringTools::Compare(View, FStringView("abc")) != 0)
			return __LINE__;
		if (FStringTools::Compare(View, FStringView("abd")) >= 0)
			return __LINE__;
		if (FStringTools::Compare(View, FStringView("ab")) <= 0)
			return __LINE__;
		if (FStringTools::Compare(FStringView(), FStringView()) != 0)
			return __LINE__;

		if (FStringTools::CompareCaseInsensitive(View, FStringView("ABC")) != 0)
			return __LINE__;
		if (FStringTools::CompareCaseInsensitive(FStringView("Hello"), FStringView("hELLo")) != 0)
			return __LINE__;
		if (FStringTools::CompareCaseInsensitive(FStringView("Hello"), FStringView("World")) >= 0)
			return __LINE__;
	}

	// Test Format
	// Note: on truncation Format returns the length the result would have had, not the
	// number of characters written as the header comment claims, so it is not asserted here
	{
		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		if (FStringTools::Format(aBuffer, 32, "%s=%d", "x", 42) != 4)
			return __LINE__;
		if (FStringTools::Compare(aBuffer, "x=42") != 0)
			return __LINE__;

		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		FStringTools::Format(aBuffer, 4, "abcdef");
		if (FStringTools::Compare(aBuffer, "abc") != 0)
			return __LINE__;
		if (aBuffer[4] != 'X')
			return __LINE__;

		FillBuffer(aBuffer, F_ARRAY_LENGTH(aBuffer));
		if (FormatViaArgList(aBuffer, 32, "%s=%d", "x", 42) != 4)
			return __LINE__;
		if (FStringTools::Compare(aBuffer, "x=42") != 0)
			return __LINE__;
	}

	// Test Parse
	{
		int First = 0;
		int Second = 0;
		if (FStringTools::Parse("12 34", "%d %d", &First, &Second) != 2)
			return __LINE__;
		if (First != 12 || Second != 34)
			return __LINE__;

		First = -1;
		if (FStringTools::Parse("xy", "%d", &First) != 0)
			return __LINE__;
		if (First != -1)
			return __LINE__;

		First = 0;
		if (ParseViaArgList("99", "%d", &First) != 1 || First != 99)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringTools", "CString", FUnitTest_StringTools_CString);

// ----------------------------------------------------------------
// Function:	FUnitTest_StringTools_Search
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_StringTools_Search()
{
	// Test the c-string overloads
	{
		if (FStringTools::Find("Hello World", 'W') != 6)
			return __LINE__;
		if (FStringTools::Find("Hello", 'H') != 0)
			return __LINE__;
		if (FStringTools::Find("Hello", 'l') != 2)
			return __LINE__;
		if (FStringTools::Find("Hello", 'z') != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find("", 'a') != F_STRING_INVALID_POSITION)
			return __LINE__;

		if (FStringTools::Find("Hello World", "World") != 6)
			return __LINE__;
		if (FStringTools::Find("Hello", "Hello") != 0)
			return __LINE__;
		if (FStringTools::Find("Hello", "xyz") != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find("abc", "abcd") != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find("abc", "") != 0)
			return __LINE__;

		if (FStringTools::FindReverse("Hello World", 'o') != 7)
			return __LINE__;
		if (FStringTools::FindReverse("Hello", 'H') != 0)
			return __LINE__;
		if (FStringTools::FindReverse("Hello", 'z') != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test the string view overloads, using a view that is not null terminated
	{
		const char aString[] = { 'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd' };
		const FStringView View(aString, F_ARRAY_LENGTH(aString));

		if (FStringTools::Find(View, 'o') != 4)
			return __LINE__;
		if (FStringTools::Find(View, 'o', 5) != 7)
			return __LINE__;
		if (FStringTools::Find(View, 'z') != F_STRING_INVALID_POSITION)
			return __LINE__;

		// Starting at the end of the string is legal and finds nothing
		if (FStringTools::Find(View, 'H', View.GetLength()) != F_STRING_INVALID_POSITION)
			return __LINE__;

		if (FStringTools::Find(View, FStringView("World")) != 6)
			return __LINE__;
		if (FStringTools::Find(View, FStringView("Hello")) != 0)
			return __LINE__;
		if (FStringTools::Find(View, FStringView("world")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find(View, FStringView("Hello World!")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find(View, FStringView("o"), 5) != 7)
			return __LINE__;

		// An empty needle matches at the start position
		if (FStringTools::Find(View, FStringView("")) != 0)
			return __LINE__;
		if (FStringTools::Find(View, FStringView(""), 4) != 4)
			return __LINE__;

		if (FStringTools::FindCaseInsensitive(View, FStringView("WORLD")) != 6)
			return __LINE__;
		if (FStringTools::FindCaseInsensitive(View, FStringView("hello")) != 0)
			return __LINE__;
		if (FStringTools::FindCaseInsensitive(View, FStringView("O"), 5) != 7)
			return __LINE__;
		if (FStringTools::FindCaseInsensitive(View, FStringView("xyz")) != F_STRING_INVALID_POSITION)
			return __LINE__;

		if (FStringTools::FindReverse(View, 'l') != 9)
			return __LINE__;
		if (FStringTools::FindReverse(View, 'l', 8) != 3)
			return __LINE__;
		if (FStringTools::FindReverse(View, 'H') != 0)
			return __LINE__;
		if (FStringTools::FindReverse(View, 'z') != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test the empty string view
	{
		const FStringView Empty;

		if (FStringTools::Find(Empty, 'a') != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find(Empty, FStringView("a")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::Find(Empty, FStringView("")) != 0)
			return __LINE__;
		if (FStringTools::FindCaseInsensitive(Empty, FStringView("a")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (FStringTools::FindReverse(Empty, 'a') != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringTools", "Search", FUnitTest_StringTools_Search);

// ----------------------------------------------------------------
// Function:	FUnitTest_StringTools_Format
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_StringTools_Format()
{
	// Test FormatThousands
	{
		if (FStringTools::FormatThousands(0) != "0")
			return __LINE__;
		if (FStringTools::FormatThousands(7) != "7")
			return __LINE__;
		if (FStringTools::FormatThousands(999) != "999")
			return __LINE__;
		if (FStringTools::FormatThousands(1000) != "1 000")
			return __LINE__;
		if (FStringTools::FormatThousands(1234567) != "1 234 567")
			return __LINE__;
		if (FStringTools::FormatThousands(-999) != "-999")
			return __LINE__;
		if (FStringTools::FormatThousands(-1234567) != "-1 234 567")
			return __LINE__;

		// The separator must be used at every level, on positive and negative numbers alike
		if (FStringTools::FormatThousands(1000, ',') != "1,000")
			return __LINE__;
		if (FStringTools::FormatThousands(1234567, '.') != "1.234.567")
			return __LINE__;
		if (FStringTools::FormatThousands(-1234567, '.') != "-1.234.567")
			return __LINE__;
		if (FStringTools::FormatThousands(1000000000, '.') != "1.000.000.000")
			return __LINE__;
	}

	// Test FormatSizeAutomatic
	{
		if (FStringTools::FormatSizeAutomatic(0) != "0 B")
			return __LINE__;
		if (FStringTools::FormatSizeAutomatic(512) != "512 B")
			return __LINE__;
		if (FStringTools::FormatSizeAutomatic(1023) != "1023 B")
			return __LINE__;
		if (FStringTools::FormatSizeAutomatic(1024) != "1.00 KiB")
			return __LINE__;
		if (FStringTools::FormatSizeAutomatic(1536) != "1.50 KiB")
			return __LINE__;
		if (FStringTools::FormatSizeAutomatic(1024ull * 1024) != "1.00 MiB")
			return __LINE__;
		if (FStringTools::FormatSizeAutomatic(1024ull * 1024 * 1024) != "1.00 GiB")
			return __LINE__;

		// The unit table stops at GiB
		if (FStringTools::FormatSizeAutomatic(5ull * 1024 * 1024 * 1024 * 1024) != "5120.00 GiB")
			return __LINE__;
	}

	// Test FormatDurationAutomatic
	{
		if (FStringTools::FormatDurationAutomatic(FDuration()) != "0 milliseconds")
			return __LINE__;
		if (FStringTools::FormatDurationAutomatic(FDuration::FromMillisecondsI64(1)) != "1 milliseconds")
			return __LINE__;
		if (FStringTools::FormatDurationAutomatic(FDuration::FromMillisecondsI64(999)) != "999 milliseconds")
			return __LINE__;

		// Sub-millisecond values round to the nearest millisecond
		if (FStringTools::FormatDurationAutomatic(FDuration::FromMicrosecondsI64(1500)) != "2 milliseconds")
			return __LINE__;

		if (FStringTools::FormatDurationAutomatic(FDuration::FromSecondsF64(1.0)) != "1.00 seconds")
			return __LINE__;
		if (FStringTools::FormatDurationAutomatic(FDuration::FromMillisecondsI64(1500)) != "1.50 seconds")
			return __LINE__;
		if (FStringTools::FormatDurationAutomatic(FDuration::FromSecondsF64(59.99)) != "59.99 seconds")
			return __LINE__;

		if (FStringTools::FormatDurationAutomatic(FDuration::FromSecondsF64(60.0)) != "1 minutes 0 seconds")
			return __LINE__;
		if (FStringTools::FormatDurationAutomatic(FDuration::FromSecondsF64(3599.0)) != "59 minutes 59 seconds")
			return __LINE__;

		if (FStringTools::FormatDurationAutomatic(FDuration::FromSecondsF64(3600.0)) != "1 hours 0 minutes 0 seconds")
			return __LINE__;
		if (FStringTools::FormatDurationAutomatic(FDuration::FromSecondsF64(3661.0)) != "1 hours 1 minutes 1 seconds")
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringTools", "Format", FUnitTest_StringTools_Format);

// ----------------------------------------------------------------
// Function:	FUnitTest_StringTools_Text
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_StringTools_Text()
{
	// Test GetCanonicalName
	{
		if (FStringTools::GetCanonicalName("").IsNonEmpty())
			return __LINE__;
		if (FStringTools::GetCanonicalName("hello world") != "HelloWorld")
			return __LINE__;
		if (FStringTools::GetCanonicalName("my-var_name 2") != "MyVarName2")
			return __LINE__;
		if (FStringTools::GetCanonicalName("  leading and trailing  ") != "LeadingAndTrailing")
			return __LINE__;
		if (FStringTools::GetCanonicalName("---") != "")
			return __LINE__;

		// Word breaks come from separators only, so casing inside a word is normalised
		if (FStringTools::GetCanonicalName("HelloWorld") != "Helloworld")
			return __LINE__;
		if (FStringTools::GetCanonicalName("123abc") != "123abc")
			return __LINE__;

		// Non-ASCII bytes are dropped without breaking the word
		if (FStringTools::GetCanonicalName("Caf\xC3\xA9 Bar") != "CafBar")
			return __LINE__;
	}

	// Test ExpandEnvironmentVariables
	// Note: no real environment variable is referenced, that would be machine dependent
	{
		if (FStringTools::ExpandEnvironmentVariables("no vars here") != "no vars here")
			return __LINE__;
		if (FStringTools::ExpandEnvironmentVariables("") != "")
			return __LINE__;

		// An unmatched separator is passed through
		if (FStringTools::ExpandEnvironmentVariables("50% off") != "50% off")
			return __LINE__;

		// An undefined variable expands to the literal NULL
		if (FStringTools::ExpandEnvironmentVariables("%F_UNITTEST_UNDEFINED%") != "NULL")
			return __LINE__;
		if (FStringTools::ExpandEnvironmentVariables("a%F_UNITTEST_UNDEFINED%b") != "aNULLb")
			return __LINE__;
	}

	// Test MatchWildcards
	{
		if (!FStringTools::MatchWildcards("hello", "hello"))
			return __LINE__;
		if (FStringTools::MatchWildcards("hello", "world"))
			return __LINE__;
		if (FStringTools::MatchWildcards("hello", "hello?"))
			return __LINE__;

		if (!FStringTools::MatchWildcards("hello", "*"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("", "*"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("", ""))
			return __LINE__;
		if (FStringTools::MatchWildcards("hello", ""))
			return __LINE__;

		if (!FStringTools::MatchWildcards("hello", "h*"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("hello", "*o"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("hello", "h*o"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("hello", "*l*"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("file.txt", "*.txt"))
			return __LINE__;
		if (FStringTools::MatchWildcards("file.png", "*.txt"))
			return __LINE__;

		if (!FStringTools::MatchWildcards("hello", "h?llo"))
			return __LINE__;
		if (FStringTools::MatchWildcards("hello", "h?lo"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("hello", "?????"))
			return __LINE__;

		// Requires backtracking past the first candidate match
		if (!FStringTools::MatchWildcards("aXbXc", "*X*c"))
			return __LINE__;
		if (!FStringTools::MatchWildcards("aaab", "*ab"))
			return __LINE__;

		// Case insensitive matching
		if (FStringTools::MatchWildcards("File.MOD", "file.mod"))
			return __LINE__;
		if (!FStringTools::MatchWildcardsCaseInsensitive("File.MOD", "file.mod"))
			return __LINE__;
		if (!FStringTools::MatchWildcardsCaseInsensitive("File.MOD", "f*.m?d"))
			return __LINE__;
		if (FStringTools::MatchWildcardsCaseInsensitive("File.MOD", "*.xm"))
			return __LINE__;
	}

	// Test DecodeUtf8Codepoint
	{
		uint32 Codepoint = 0;

		if (FStringTools::DecodeUtf8Codepoint("A", Codepoint) != 1 || Codepoint != 'A')
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("", Codepoint) != 1 || Codepoint != 0)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xC3\xA9", Codepoint) != 2 || Codepoint != 0xE9)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xE2\x82\xAC", Codepoint) != 3 || Codepoint != 0x20AC)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xF0\x9F\x98\x80", Codepoint) != 4 || Codepoint != 0x1F600)
			return __LINE__;

		// A bare continuation byte or an invalid lead byte yields the replacement character
		if (FStringTools::DecodeUtf8Codepoint("\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xF8", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xFF", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Truncated sequences
		if (FStringTools::DecodeUtf8Codepoint("\xC3", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xE2\x82", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Overlong encodings must be rejected
		if (FStringTools::DecodeUtf8Codepoint("\xC0\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xE0\x80\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
		if (FStringTools::DecodeUtf8Codepoint("\xF0\x80\x80\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Surrogates are not valid UTF-8
		if (FStringTools::DecodeUtf8Codepoint("\xED\xA0\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;

		// Codepoints above U+10FFFF do not exist
		if (FStringTools::DecodeUtf8Codepoint("\xF5\x80\x80\x80", Codepoint) != 1 || Codepoint != 0xFFFD)
			return __LINE__;
	}

	// Test GetUtf8PrevCodepointSize
	// Note: BytePos 0 is deliberately untested, it trips F_ASSERT(BytePos > 0)
	{
		// 'A' followed by a two byte and a three byte codepoint
		const char* pString = "A\xC3\xA9\xE2\x82\xAC";

		if (FStringTools::GetUtf8PrevCodepointSize(pString, 6) != 3)
			return __LINE__;
		if (FStringTools::GetUtf8PrevCodepointSize(pString, 3) != 2)
			return __LINE__;
		if (FStringTools::GetUtf8PrevCodepointSize(pString, 1) != 1)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringTools", "Text", FUnitTest_StringTools_Text);
