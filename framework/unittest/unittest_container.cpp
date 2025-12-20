// ----------------------------------------------------------------
// File: unittest_array.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/random/random.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/container/path.h>
#include <framework/base/container/propertymap.h>
#include <framework/base/container/map.h>
#include <framework/base/container/hashmap.h>
#include <framework/base/container/treemap.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Class:		FArrayTester
// Description: N/A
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

// ----------------------------------------------------------------
// Function:	FUnitTest_FString
// Description: N/A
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
		fp32 f = Str.ParseFloat();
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
F_UNITTEST_REGISTER("FString", FUnitTest_FString);

// ----------------------------------------------------------------
// Function:	FUnitTest_FPath
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FPath()
{
	// Test move semantics
	{
		// Make random path string
		FPath Path;
		{
			const int Length = 1024;

			FRandom Random;
			FString Str;
			Str.SetLength(Length);
			for (int i = 0; i < Length; i++)
				Str[i] = (char)(' ' + Random.RandomUInt32() % 95);

			Path = FPath::ConstructAuto(Str);
		}

		// Copy
		FPath Path2 = Path;
		if (Path.GetString().IsEmpty())
			return __LINE__;

		// Move construct
		FPath Path3 = FMove(Path);
		if (Path.GetString().IsNonEmpty())
			return __LINE__;

		// Move assign
		Path2 = FMove(Path3);
		if (Path3.GetString().IsNonEmpty())
			return __LINE__;
	}

	// Test construction methods
	{
		FPath PathAuto = FPath::ConstructAuto("test/path/file.txt");
		if (PathAuto.IsEmpty())
			return __LINE__;

		FPath PathFile = FPath::ConstructFilename("file.txt");
		if (PathFile.IsEmpty())
			return __LINE__;

		FPath PathDir = FPath::ConstructDirectory("test/dir/");
		if (PathDir.IsEmpty())
			return __LINE__;
	}

	// Test basic accessors
	{
		FPath Path = FPath::ConstructAuto("test/path/file.txt");
		if (Path.GetPtr() == nullptr)
			return __LINE__;
		if (Path.GetString().IsEmpty())
			return __LINE__;
		if (Path.IsEmpty())
			return __LINE__;
	}

	// Test Clear
	{
		FPath Path = FPath::ConstructAuto("test/path");
		Path.Clear();
		if (!Path.IsEmpty())
			return __LINE__;
	}

	// Test filename operations
	{
		FPath Path = FPath::ConstructFilename("test/path/file.txt");

		FPath Filename = Path.GetFilename();
		if (Filename.GetString() != "file.txt")
			return __LINE__;

		FString FilenameNoExt = Path.GetFilenameWithoutExtension();
		if (FilenameNoExt != "file")
			return __LINE__;

		FString Ext = Path.GetFileExtension();
		if (Ext != "txt")
			return __LINE__;

		const char* ExtPtr = Path.GetFileExtensionPtr();
		if (FStringTools::Compare(ExtPtr, "txt") != 0)
			return __LINE__;
	}

	// Test directory operations
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");

		FPath Dirs = Path.GetDirectories();
		FString DirsStr = Dirs.GetString();
		if (DirsStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (DirsStr.Find(FString("dir2")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (DirsStr.Find(FString("dir3")) == F_STRING_INVALID_POSITION)
			return __LINE__;

		int NumDirs = Path.GetNumDirectories();
		if (NumDirs != 3)
			return __LINE__;
	}

	// Test StripDirectories
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/file.txt");
		Path.StripDirectories();
		if (Path.GetString() != "file.txt")
			return __LINE__;
	}

	// Test StripFilename
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/file.txt");
		Path.StripFilename();
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString("file.txt")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test StripFileExtension
	{
		FPath Path = FPath::ConstructFilename("test/file.txt");
		Path.StripFileExtension();
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString(".txt")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test SetFilename
	{
		FPath Path = FPath::ConstructFilename("test/oldfile.txt");
		Path.SetFilename("newfile.dat");
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString("newfile.dat")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("oldfile")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test SetFileExtension
	{
		FPath Path = FPath::ConstructFilename("test/file.txt");
		Path.SetFileExtension("dat");
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString(".dat")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString(".txt")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test PopDirectory
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");
		int InitialDirs = Path.GetNumDirectories();
		Path.PopDirectory();
		int AfterDirs = Path.GetNumDirectories();
		if (AfterDirs != InitialDirs - 1)
			return __LINE__;
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test GetTail
	{
		FPath Path = FPath::ConstructFilename("dir1/dir2/dir3/file.txt");
		FPath Tail = Path.GetTail(2);
		FString TailStr = Tail.GetString();
		if (TailStr.Find(FString("dir3")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (TailStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (TailStr.Find(FString("dir1")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test Concatenate
	{
		FPath Path1 = FPath::ConstructDirectory("dir1/dir2");
		FPath Path2 = FPath::ConstructFilename("dir3/file.txt");
		Path1.Concatenate(Path2);
		FString PathStr = Path1.GetString();
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("dir2")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("dir3")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test operator +=
	{
		FPath Path1 = FPath::ConstructDirectory("dir1");
		FPath Path2 = FPath::ConstructFilename("file.txt");
		Path1 += Path2;
		FString PathStr = Path1.GetString();
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test operator +
	{
		FPath Path1 = FPath::ConstructDirectory("dir1");
		FPath Path2 = FPath::ConstructFilename("file.txt");
		FPath Path3 = Path1 + Path2;
		FString PathStr = Path3.GetString();
		if (PathStr.Find(FString("dir1")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("file.txt")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test MakeLowerCase
	{
		FPath Path = FPath::ConstructFilename("TEST/PATH/FILE.TXT");
		Path.MakeLowerCase();
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString("TEST")) != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("test")) == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test Replace
	{
		FPath Path = FPath::ConstructFilename("old/path/to/file.txt");
		FPath OldPath = FPath::ConstructDirectory("old/path");
		FPath NewPath = FPath::ConstructDirectory("new/location");
		bool bReplaced = Path.Replace(OldPath, NewPath);
		if (!bReplaced)
			return __LINE__;
		FString PathStr = Path.GetString();
		if (PathStr.Find(FString("new/location")) == F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathStr.Find(FString("old/path")) != F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	// Test comparison operators
	{
		FPath Path1 = FPath::ConstructAuto("test/path");
		FPath Path2 = FPath::ConstructAuto("test/path");
		FPath Path3 = FPath::ConstructAuto("other/path");

		if (!(Path1 == Path2))
			return __LINE__;
		if (Path1 != Path2)
			return __LINE__;
		if (Path1 == Path3)
			return __LINE__;
		if (!(Path1 != Path3))
			return __LINE__;
	}

	// Test assignment operators
	{
		FPath Path1 = FPath::ConstructAuto("test/path");
		FPath Path2;
		Path2 = Path1;
		if (Path2.GetString() != Path1.GetString())
			return __LINE__;
	}

	// Test IsFilePath and IsDirectoryPath
	{
		FPath FilePath = FPath::ConstructFilename("test/file.txt");
		if (!FilePath.IsFilePath())
			return __LINE__;

		FPath DirPath = FPath::ConstructDirectory("test/dir/");
		if (!DirPath.IsDirectoryPath())
			return __LINE__;
	}

	// Test IsFilePath and IsDirectoryPath using auto construction
	{
		FPath FilePath = FPath::ConstructAuto("test/file.txt");
		if (!FilePath.IsFilePath())
			return __LINE__;

		FPath DirPath = FPath::ConstructAuto("test/dir/");
		if (!DirPath.IsDirectoryPath())
			return __LINE__;
	}

	// Test IsRelative and IsAbsolute
	{
		FPath RelPath = FPath::ConstructAuto("relative/path");
		if (!RelPath.IsRelative())
			return __LINE__;
		if (RelPath.IsAbsolute())
			return __LINE__;
	}

	// Test conversion to FString
	{
		FPath Path = FPath::ConstructAuto("test/path");
		const FString& Str = Path;
		if (Str.IsEmpty())
			return __LINE__;
		if (Str != Path.GetString())
			return __LINE__;
	}

	// Test CleanUp
	{
		FPath Path = FPath::ConstructAuto("./dir1/../dir2/../dir3/./dir4/../../././file.txt");
		Path.CleanUp();
		FString PathString = Path.GetString();
		if (PathString != "file.txt")
			return __LINE__;
		if (PathString.Find("dir2") != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathString.Find("/./") != F_STRING_INVALID_POSITION)
			return __LINE__;
		if (PathString.Find("dir4") != F_STRING_INVALID_POSITION)
			return __LINE__;

		Path = FPath::ConstructAuto(".././dir1/dir2/../");
		Path.CleanUp();
		PathString = Path.GetString();
		if (PathString != "../dir1/")
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FPath", FUnitTest_FPath);

// ----------------------------------------------------------------
// Function:	TestMap
// Description: N/A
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
// Function:	FUnitTest_FMap
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FMap()
{
	// Test FMap
	{
		const int Result = TestMap<FMap>();
		if (Result != 0)
			return Result;
	}

	// Test FHashMap
	{
		const int Result = TestMap<FHashMap>();
		if (Result != 0)
			return Result + 10000;
	}

	// Test FTreeMap
	{
		const int Result = TestMap<FTreeMap>();
		if (Result != 0)
			return Result + 20000;
	}

	return 0;
}
F_UNITTEST_REGISTER("FMap", FUnitTest_FMap);
