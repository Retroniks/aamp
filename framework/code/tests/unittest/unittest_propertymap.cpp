// ----------------------------------------------------------------
// File: unittest_propertymap.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertymap.h>
#include <framework/base/container/propertyutil.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/types/guid.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	WritePropertyMapTextFile
// Description:	Helper to write a small property map text file
// ----------------------------------------------------------------
static bool WritePropertyMapTextFile(const FString& Path, const FString& Contents)
{
	const FFileHandle hFile = FFileSystem::OpenWrite(Path);
	if (hFile == F_FILE_INVALID_HANDLE)
		return false;

	FFileSystem::Write(hFile, Contents.GetPtr(), Contents.GetLength());
	FFileSystem::Close(hFile);
	return true;
}

// ----------------------------------------------------------------
// Class:		FPropertyDependencyCollector
// Description:	Collects property file dependency callbacks
// ----------------------------------------------------------------
class FPropertyDependencyCollector
{
public:
	// Add a dependency path
	bool Add(const FString& Path)
	{
		m_Paths.PushBack(Path);
		return true;
	}

	FArray<FString> m_Paths;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FPropertyMap
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FPropertyMap()
{
	// Test basic property insertion and retrieval
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("String", "Hello World");
		Map.SetPropertyValue("Int", 123);
		Map.SetPropertyValue("Float", 456.7f);
		Map.SetPropertyValue("Bool", true);

		FString StrValue;
		int IntValue;
		float32 FloatValue;
		bool BoolValue;

		if (!Map.GetPropertyValue("String", StrValue) || StrValue != "Hello World")
			return __LINE__;
		if (!Map.GetPropertyValue("Int", IntValue) || IntValue != 123)
			return __LINE__;
		if (!Map.GetPropertyValue("Float", FloatValue) || FloatValue < 456.6f || FloatValue > 456.8f)
			return __LINE__;
		if (!Map.GetPropertyValue("Bool", BoolValue) || !BoolValue)
			return __LINE__;

		if (Map.GetNumValues() != 4)
			return __LINE__;
	}

	// Test vector types
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Vec2", vec2(1, 2));
		Map.SetPropertyValue("Vec3", vec3(1, 2, 3));
		Map.SetPropertyValue("Vec4", vec4(1, 2, 3, 4));

		vec2 Vec2Value;
		vec3 Vec3Value;
		vec4 Vec4Value;

		if (!Map.GetPropertyValue("Vec2", Vec2Value) || Vec2Value != vec2(1, 2))
			return __LINE__;
		if (!Map.GetPropertyValue("Vec3", Vec3Value) || Vec3Value != vec3(1, 2, 3))
			return __LINE__;
		if (!Map.GetPropertyValue("Vec4", Vec4Value) || Vec4Value != vec4(1, 2, 3, 4))
			return __LINE__;
	}

	// Test IsKeyUsed and type checking
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("MyInt", 42);
		Map.SetMap("MyMap", FPropertyMapStringKey());

		if (!Map.IsKeyUsed("MyInt"))
			return __LINE__;
		if (Map.IsKeyUsed("NonExistent"))
			return __LINE__;
		
		if (!Map.IsProperty("MyInt"))
			return __LINE__;
		if (!Map.IsMap("MyMap"))
			return __LINE__;
		if (Map.IsProperty("MyMap"))
			return __LINE__;
		if (Map.IsMap("MyInt"))
			return __LINE__;
	}

	// Test nested maps
	{
		FPropertyMapStringKey OuterMap;
		FPropertyMapStringKey InnerMap;
		
		InnerMap.SetPropertyValue("InnerValue", 100);
		OuterMap.SetMap("Inner", InnerMap);

		const auto& RetrievedInner = OuterMap.GetMap("Inner");
		int Value;
		if (!RetrievedInner.GetPropertyValue("InnerValue", Value) || Value != 100)
			return __LINE__;
	}

	// Test arrays
	{
		FPropertyMapStringKey Map;
		
		FPropertyMapStringKey::LValueType* pArrayValues = new FPropertyMapStringKey::LValueType[3];
		pArrayValues[0] = FPropertyMapStringKey::LValueType(new FProperty());
		pArrayValues[1] = FPropertyMapStringKey::LValueType(new FProperty());
		pArrayValues[2] = FPropertyMapStringKey::LValueType(new FProperty());
		pArrayValues[0].GetProperty().SetValue(10);
		pArrayValues[1].GetProperty().SetValue(20);
		pArrayValues[2].GetProperty().SetValue(30);
		
		Map.SetArray("Numbers", pArrayValues, 3);

		if (!Map.IsArray("Numbers"))
			return __LINE__;

		const auto* pValue = Map.GetValue("Numbers");
		if (!pValue || !pValue->IsArray())
			return __LINE__;
		if (pValue->GetArrayLength() != 3)
			return __LINE__;

		// Test GetArrayValues helper
		FArray<int> ArrayValues;
		if (!Map.GetArrayValues("Numbers", ArrayValues))
			return __LINE__;
		if (ArrayValues.GetNum() != 3)
			return __LINE__;
		if (ArrayValues[0] != 10 || ArrayValues[1] != 20 || ArrayValues[2] != 30)
			return __LINE__;
	}

	// Test copy constructor
	{
		FPropertyMapStringKey Map1;
		Map1.SetPropertyValue("Value1", 100);
		Map1.SetPropertyValue("Value2", "Test");

		FPropertyMapStringKey Map2 = Map1;
		
		int IntValue;
		FString StrValue;
		if (!Map2.GetPropertyValue("Value1", IntValue) || IntValue != 100)
			return __LINE__;
		if (!Map2.GetPropertyValue("Value2", StrValue) || StrValue != "Test")
			return __LINE__;

		// Modify original, copy should be unaffected
		Map1.SetPropertyValue("Value1", 200);
		if (!Map2.GetPropertyValue("Value1", IntValue) || IntValue != 100)
			return __LINE__;
	}

	// Test move semantics
	{
		FPropertyMapStringKey Map1;
		Map1.SetPropertyValue("MoveTest", 999);

		FPropertyMapStringKey Map2 = FMove(Map1);
		
		if (!Map1.IsEmpty())
			return __LINE__;
		
		int Value;
		if (!Map2.GetPropertyValue("MoveTest", Value) || Value != 999)
			return __LINE__;
	}

	// Test assignment operator
	{
		FPropertyMapStringKey Map1;
		Map1.SetPropertyValue("Assign", 777);

		FPropertyMapStringKey Map2;
		Map2 = Map1;

		int Value;
		if (!Map2.GetPropertyValue("Assign", Value) || Value != 777)
			return __LINE__;
	}

	// Test Remove
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Key1", 1);
		Map.SetPropertyValue("Key2", 2);
		Map.SetPropertyValue("Key3", 3);

		if (Map.GetNumValues() != 3)
			return __LINE__;

		if (!Map.Remove("Key2"))
			return __LINE__;
		if (Map.GetNumValues() != 2)
			return __LINE__;
		if (Map.IsKeyUsed("Key2"))
			return __LINE__;

		// Try removing non-existent key
		if (Map.Remove("NonExistent"))
			return __LINE__;
	}

	// Test RemoveAllMapValues
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Prop1", 1);
		Map.SetMap("SubMap1", FPropertyMapStringKey());
		Map.SetPropertyValue("Prop2", 2);
		Map.SetMap("SubMap2", FPropertyMapStringKey());

		if (Map.GetNumValues() != 4)
			return __LINE__;

		Map.RemoveAllMapValues();

		if (Map.GetNumValues() != 2)
			return __LINE__;
		if (!Map.IsProperty("Prop1"))
			return __LINE__;
		if (!Map.IsProperty("Prop2"))
			return __LINE__;
		if (Map.IsKeyUsed("SubMap1") || Map.IsKeyUsed("SubMap2"))
			return __LINE__;
	}

	// Test Clear
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Test1", 1);
		Map.SetPropertyValue("Test2", 2);

		if (Map.IsEmpty())
			return __LINE__;

		Map.Clear();

		if (!Map.IsEmpty())
			return __LINE__;
		if (Map.GetNumValues() != 0)
			return __LINE__;
	}

	// Test IsEmpty
	{
		FPropertyMapStringKey Map;
		if (!Map.IsEmpty())
			return __LINE__;

		Map.SetPropertyValue("Test", 1);
		if (Map.IsEmpty())
			return __LINE__;
	}

	// Test GetPropertyValue with default value
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Exists", 42);

		int Value;
		if (!Map.GetPropertyValue("Exists", Value, 100) || Value != 42)
			return __LINE__;

		// Non-existent key should return default
		if (Map.GetPropertyValue("NotExists", Value, 100) || Value != 100)
			return __LINE__;
	}

	// Test ReturnPropertyValue
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Return", 333);

		int Value = Map.ReturnPropertyValue<int>("Return");
		if (Value != 333)
			return __LINE__;

		// Test with default value
		Value = Map.ReturnPropertyValue<int>("NotExists", 999);
		if (Value != 999)
			return __LINE__;
	}

	// Test GetValueAsString
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("IntAsStr", 42);
		Map.SetPropertyValue("FloatAsStr", 3.14f);

		FString StrValue;
		if (!Map.GetValueAsString("IntAsStr", StrValue))
			return __LINE__;
		// Just verify it returns something, exact format may vary
		if (StrValue.IsEmpty())
			return __LINE__;
	}

	// Test Join (merging maps)
	{
		FPropertyMapStringKey Parent;
		Parent.SetPropertyValue("ParentOnly", 1);
		Parent.SetPropertyValue("SharedKey", 10);

		FPropertyMapStringKey Child;
		Child.SetPropertyValue("ChildOnly", 2);
		Child.SetPropertyValue("SharedKey", 20);

		Child.Join(Parent);

		// Child should have both keys, with child's value for shared key
		int Value;
		if (!Child.GetPropertyValue("ParentOnly", Value) || Value != 1)
			return __LINE__;
		if (!Child.GetPropertyValue("ChildOnly", Value) || Value != 2)
			return __LINE__;
		if (!Child.GetPropertyValue("SharedKey", Value) || Value != 20)
			return __LINE__;
	}

	// Test equality operators
	{
		FPropertyMapStringKey Map1;
		Map1.SetPropertyValue("Key", 100);

		FPropertyMapStringKey Map2;
		Map2.SetPropertyValue("Key", 100);

		if (!(Map1 == Map2))
			return __LINE__;
		if (Map1 != Map2)
			return __LINE__;

		Map2.SetPropertyValue("Key", 200);
		if (Map1 == Map2)
			return __LINE__;
		if (!(Map1 != Map2))
			return __LINE__;
	}

	// Test iterator
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("A", 1);
		Map.SetPropertyValue("B", 2);
		Map.SetPropertyValue("C", 3);

		int Count = 0;
		for (auto It = Map.GetIterator(); It.IsValid(); ++It)
		{
			Count++;
		}

		if (Count != 3)
			return __LINE__;
	}

	// Test range-based for loop
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("X", 1);
		Map.SetPropertyValue("Y", 2);

		int Count = 0;
		for (const auto& Value : Map)
		{
			(void)Value;
			Count++;
		}

		if (Count != 2)
			return __LINE__;
	}

	// Test Remove by iterator
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Keep", 1);
		Map.SetPropertyValue("Remove", 2);
		Map.SetPropertyValue("AlsoKeep", 3);

		for (auto It = Map.GetIterator(); It.IsValid(); )
		{
			if (It.GetKey() == FPropertyMapStringKey::LKeyType("Remove"))
				It = Map.Remove(It);
			else
				++It;
		}

		if (Map.GetNumValues() != 2)
			return __LINE__;
		if (Map.IsKeyUsed("Remove"))
			return __LINE__;
	}

	// Test GetMapFromPath
	{
		FPropertyMapStringKey Map;
		auto& Level1 = Map.GetMapFromPath("Level1");
		auto& Level2 = Level1.GetMapFromPath("Level2");
		Level2.SetPropertyValue("DeepValue", 12345);

		// Retrieve using path
		const auto& Retrieved = Map.GetMapFromPath("Level1:Level2");
		int Value;
		if (!Retrieved.GetPropertyValue("DeepValue", Value) || Value != 12345)
			return __LINE__;
	}

	// Test complex nested structure with copy
	{
		FPropertyMapStringKey Root;
		
		FPropertyMapStringKey Config;
		Config.SetPropertyValue("Width", 1920);
		Config.SetPropertyValue("Height", 1080);
		
		Root.SetMap("Config", Config);
		Root.SetPropertyValue("Name", "TestApp");

		// Copy entire structure
		FPropertyMapStringKey RootCopy = Root;

		// Verify copy
		const auto& ConfigCopy = RootCopy.GetMap("Config");
		int Width, Height;
		FString Name;
		
		if (!ConfigCopy.GetPropertyValue("Width", Width) || Width != 1920)
			return __LINE__;
		if (!ConfigCopy.GetPropertyValue("Height", Height) || Height != 1080)
			return __LINE__;
		if (!RootCopy.GetPropertyValue("Name", Name) || Name != "TestApp")
			return __LINE__;
	}

	// Test text parsing of empty arrays
	{
		FGuid64 Guid;
		Guid.Generate();
		const FString ValidPath = Guid.GetStringValue() + ".tmp";

		int ErrorLine = 0;

		if (!WritePropertyMapTextFile(ValidPath, "\"Values\": [],\n\"Nested\": [[], \"item\"],\n\"Name\": \"ok\"\n"))
			ErrorLine = __LINE__;
		else
		{
			FPropertyMapStringKey Map;
			if (!FPropertyUtil::ParseText(ValidPath, Map))
				ErrorLine = __LINE__;
			else if (!Map.IsArray("Values"))
				ErrorLine = __LINE__;
			else
			{
				const FPropertyMapStringKey::LValueType* pValue = Map.GetValue("Values");
				if (pValue == nullptr || pValue->GetArrayLength() != 0)
					ErrorLine = __LINE__;

				FString Name;
				if (ErrorLine == 0 && (!Map.GetPropertyValue("Name", Name) || Name != "ok"))
					ErrorLine = __LINE__;
			}
			if (ErrorLine == 0)
			{
				const FPropertyMapStringKey::LValueType* pNested = Map.GetValue("Nested");
				if (pNested == nullptr || !pNested->IsArray() || pNested->GetArrayLength() != 2)
					ErrorLine = __LINE__;
				else if (!pNested->GetArray()[0].IsArray() || pNested->GetArray()[0].GetArrayLength() != 0)
					ErrorLine = __LINE__;
			}
		}

		FFileSystem::DeleteFile(ValidPath);
		if (ErrorLine != 0)
			return ErrorLine;
	}

	// Strings with quotes and backslashes read back as written
	{
		FGuid64 Guid;
		Guid.Generate();
		const FString Path = Guid.GetStringValue() + ".tmp";

		FPropertyMapStringKey Map;
		Map.SetPropertyValue("Quotes", FString("it's \"hi\" ''"));
		Map.SetPropertyValue("Back\\slash", FString("C:\\dir\\"));

		int ErrorLine = 0;
		FPropertyMapStringKey Copy;
		if (!FPropertyUtil::WriteText(Path, Map))
			ErrorLine = __LINE__;
		else if (!FPropertyUtil::ParseText(Path, Copy))
			ErrorLine = __LINE__;
		else if (Copy.ReturnPropertyValue<FString>("Quotes") != "it's \"hi\" ''" || Copy.ReturnPropertyValue<FString>("Back\\slash") != "C:\\dir\\")
			ErrorLine = __LINE__;

		FFileSystem::DeleteFile(Path);
		if (ErrorLine != 0)
			return ErrorLine;
	}

	// Two single quotes keep double quotes and backslashes as they are
	{
		FGuid64 Guid;
		Guid.Generate();
		const FString Path = Guid.GetStringValue() + ".tmp";

		int ErrorLine = 0;
		FPropertyMapStringKey Map;
		if (!WritePropertyMapTextFile(Path, "\"Code\": ''a \"b\" \\n''"))
			ErrorLine = __LINE__;
		else if (!FPropertyUtil::ParseText(Path, Map))
			ErrorLine = __LINE__;
		else if (Map.ReturnPropertyValue<FString>("Code") != "a \"b\" \\n")
			ErrorLine = __LINE__;

		FFileSystem::DeleteFile(Path);
		if (ErrorLine != 0)
			return ErrorLine;
	}

	// Test text property file dependency callbacks
	{
		FGuid64 Guid;
		Guid.Generate();
		const FString BaseName = Guid.GetStringValue();
		const FString RootPath = BaseName + ".tmp";
		const FString ParentPath = BaseName + "_parent.tmp";

		int ErrorLine = 0;
		if (!WritePropertyMapTextFile(ParentPath, "\"Parent\": \"yes\"\n"))
			ErrorLine = __LINE__;
		else if (!WritePropertyMapTextFile(RootPath, FStringFormat("join: file \"%s\",\n\"Child\": \"yes\"\n", ParentPath.GetPtr())))
			ErrorLine = __LINE__;
		else
		{
			FPropertyDependencyCollector Collector;
			const FDelegate<bool(const FString&)> DependencyCallback = FDelegateFactory::Create<&FPropertyDependencyCollector::Add>(&Collector);
			FPropertyMapStringKey Map;
			if (!FPropertyUtil::ParseText(RootPath, Map, &DependencyCallback))
				ErrorLine = __LINE__;
			else if (Collector.m_Paths.GetNum() != 2)
				ErrorLine = __LINE__;
			else if (Collector.m_Paths[0] != RootPath || Collector.m_Paths[1] != ParentPath)
				ErrorLine = __LINE__;
		}

		FFileSystem::DeleteFile(RootPath);
		FFileSystem::DeleteFile(ParentPath);
		if (ErrorLine != 0)
			return ErrorLine;
	}

	// Keys before a file join override it and inherit missing nested properties
	{
		FGuid64 Guid;
		Guid.Generate();
		const FString ParentPath = Guid.GetStringValue() + "_base.tmp";
		const FString ChildPath = Guid.GetStringValue() + "_theme.tmp";
		int ErrorLine = 0;
		if (!WritePropertyMapTextFile(ParentPath, "\"Brushes\": { \"Button\": { \"Bitmap\": \"base.png\", \"Margin\": int \"4\" } }, \"Fonts\": { \"Size\": int \"14\" }"))
			ErrorLine = __LINE__;
		else if (!WritePropertyMapTextFile(ChildPath, FStringFormat("\"Brushes\": { \"Button\": { \"Bitmap\": \"light.png\" } }, join: file \"%s\"", ParentPath.GetPtr())))
			ErrorLine = __LINE__;
		else
		{
			FPropertyMapStringKey Map;
			if (!FPropertyUtil::ParseText(ChildPath, Map))
				ErrorLine = __LINE__;
			else
			{
				const auto& Brush = Map.GetMap("Brushes").GetMap("Button");
				if (Brush.ReturnPropertyValue<FString>("Bitmap") != "light.png" || Brush.ReturnPropertyValue<int>("Margin") != 4 || Map.GetMap("Fonts").ReturnPropertyValue<int>("Size") != 14)
					ErrorLine = __LINE__;
			}
		}
		FFileSystem::DeleteFile(ChildPath);
		FFileSystem::DeleteFile(ParentPath);
		if (ErrorLine != 0)
			return ErrorLine;
	}

	return 0;
}
F_UNITTEST_REGISTER("FPropertyMap", nullptr, FUnitTest_FPropertyMap);

// ----------------------------------------------------------------
// Function:	FUnitTest_FStringKey
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FStringKey()
{
	// Keys compare case-insensitively and keep their casing
	{
		const FStringKey Key = "WindowSize";
		if (Key != "WINDOWSIZE")
			return __LINE__;
		if (Key != FString("windowsize"))
			return __LINE__;
		if (!(FString("WINDOWSIZE") == Key))
			return __LINE__;
		if (Key == "WindowSizes")
			return __LINE__;
		if (Key.GetPtr() != FString("WindowSize"))
			return __LINE__;
	}

	// Keys are ordered by their uppercased characters, so _ sorts after letters
	{
		if (!(FStringKey("ab") < FStringKey("A_B")) || FStringKey("A_B") < FStringKey("ab"))
			return __LINE__;
		if (FStringKey("abc") < FStringKey("ABC") || FStringKey("ABC") < FStringKey("abc"))
			return __LINE__;
	}

	// Lookups ignore case and the key keeps the casing it was first set with
	{
		FPropertyMapStringKey Map;
		Map.SetPropertyValue("WINDOWSIZE", 1);
		Map.SetPropertyValue("WindowSize", 2);

		if (Map.GetNumValues() != 1 || Map.ReturnPropertyValue<int>("windowsize") != 2)
			return __LINE__;
		if (Map.GetIterator().GetKey().GetPtr() != FString("WINDOWSIZE"))
			return __LINE__;
	}

	// Text and hash keys hash the same name to the same value
	{
		if (FHashTraits<FStringKey>::Hash("WindowSize") != FHashKey("WINDOWSIZE").GetHash())
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FStringKey", nullptr, FUnitTest_FStringKey);
