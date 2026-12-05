// ----------------------------------------------------------------
// Reader: propertyutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/io/filestream.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/text/scanner_ini.h>
#include "propertyutil.h"
#include "propertymap.h"

uint32 FPropertyUtil::ms_SequentialKey = 0;

// ----------------------------------------------------------------
// Function:	FPropertyUtil
// Description:	N/A
// ----------------------------------------------------------------
FPropertyUtil::FPropertyUtil()
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyUtil
// Description:	N/A
// ----------------------------------------------------------------
FPropertyUtil::~FPropertyUtil()
{
}

// ----------------------------------------------------------------
// Function:	ConvertStringToHashKeyNode
// Description:	N/A
// ----------------------------------------------------------------
static void ConvertStringToHashKeyNode(const FPropertyMapStringKey::LValueType& In, FPropertyMapHashKey::LValueType& rOut)
{
	if (In.IsProperty())
	{
		rOut = FPropertyMapHashKey::LValueType(new FProperty(In.GetProperty()));
	}
	else if (In.IsMap())
	{
		FPropertyMapHashKey* pMap = new FPropertyMapHashKey;
		FPropertyUtil::ConvertStringToHashKey(In.GetMap(), *pMap);
		rOut = FPropertyMapHashKey::LValueType(pMap);
	}
	else if (In.IsArray())
	{
		const auto pNodes = In.GetArray();
		const auto nNodes = In.GetArrayLength();
		auto pNodesCopy = new FPropertyMapHashKey::LValueType [nNodes];

		for (int i = 0; i < nNodes; i++)
			ConvertStringToHashKeyNode(pNodes[i], pNodesCopy[i]);

		rOut = FPropertyMapHashKey::LValueType(pNodesCopy, nNodes);
	}
}

// ----------------------------------------------------------------
// Function:	ConvertStringToHashKey
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUtil::ConvertStringToHashKey(const FPropertyMapStringKey& In, FPropertyMapHashKey& rOut)
{
	rOut.Clear();

	for (auto It = In.GetIterator(); It.IsValid(); ++It)
	{
		FPropertyMapHashKey::LValueType Node;
		ConvertStringToHashKeyNode(*It, Node);
		rOut.SetValue(It.GetKey(), Node);
	}
}

// ----------------------------------------------------------------
// Function:	ConvertHashToStringKeyNode
// Description:	N/A
// ----------------------------------------------------------------
static void ConvertHashToStringKeyNode(const FPropertyMapHashKey::LValueType& In, FPropertyMapStringKey::LValueType& rOut)
{
	if (In.IsProperty())
	{
		rOut = FPropertyMapStringKey::LValueType(new FProperty(In.GetProperty()));
	}
	else if (In.IsMap())
	{
		FPropertyMapStringKey* pMap = new FPropertyMapStringKey;
		FPropertyUtil::ConvertHashToStringKey(In.GetMap(), *pMap);
		rOut = FPropertyMapStringKey::LValueType(pMap);
	}
	else if (In.IsArray())
	{
		const auto pNodes = In.GetArray();
		const auto nNodes = In.GetArrayLength();
		auto pNodesCopy = new FPropertyMapStringKey::LValueType [nNodes];

		for (int i = 0; i < nNodes; i++)
			ConvertHashToStringKeyNode(pNodes[i], pNodesCopy[i]);

		rOut = FPropertyMapStringKey::LValueType(pNodesCopy, nNodes);
	}
}

// ----------------------------------------------------------------
// Function:	ConvertHashToStringKey
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUtil::ConvertHashToStringKey(const FPropertyMapHashKey& In, FPropertyMapStringKey& rOut)
{
	rOut.Clear();

	FString Key;

	for (auto It = In.GetIterator(); It.IsValid(); ++It)
	{
		Key.Format("%x", It.GetKey().GetHash());

		FPropertyMapStringKey::LValueType Node;
		ConvertHashToStringKeyNode(*It, Node);
		rOut.SetValue(Key, Node);
	}
}

// ----------------------------------------------------------------
// Function:	ParseINI
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUtil::ParseINI(const FString& Filename, FPropertyMapStringKey& rProperties)
{
	auto Reader = FVirtualFileSystem::OpenRead(Filename);
	if (!Reader)
		return false;

	rProperties.Clear();

	FString TokenString;
	FScanner_INI Scanner(Reader);
	FPropertyMapStringKey* pSection = &rProperties;

	while (true)
	{
		const auto Token = Scanner.ScanNext(TokenString);

		switch (Token)
		{
		case FScanner_INI::TOKEN_SECTION:
			pSection = &rProperties.GetMap(TokenString);
			break;

		case FScanner_INI::TOKEN_PROPERTY:
		{
			const int iSeparator = TokenString.Find('=');
			if (iSeparator == F_STRING_INVALID_POSITION)
			{
				Scanner.LogError(FStringFormat("expected '=' in '%s'", TokenString.GetPtr()));
				return false;
			}

			FProperty& rProperty = pSection->GetProperty(TokenString.GetSubstring(0, iSeparator));
			rProperty.SetValue(TokenString.GetSubstring(iSeparator + 1));
			break;
		}

		case FScanner_INI::TOKEN_EOF:
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	WriteINI
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteINI(const FString& Filename, const FPropertyMapStringKey& Properties)
{
	const auto WriteProperty = [](FWriter& rFile, const FPropertyMapStringKey::LConstValueIterator& It)
	{
		if (It->IsProperty())
		{
			FString Value;
			F_VERIFY(It->GetProperty().GetValueAsString(Value));

			FStreamUtil::WriteString(rFile, It.GetKey());
			FStreamUtil::WriteString(rFile, "=");
			FStreamUtil::WriteString(rFile, Value);
			FStreamUtil::WriteNewLine(rFile);
		}
		else if (It->IsArray())
		{
			F_BREAKPOINT; // Not supported
		}
	};

	auto File = FVirtualFileSystem::OpenWrite(Filename);
	if (!File || !File->IsReady())
		return false;

	bool bNeedsSeparator = false;

	// Save root properties
	for (auto It = Properties.GetIterator(); It.IsValid(); ++It)
	{
		if (It->IsProperty())
		{
			bNeedsSeparator = true;
			WriteProperty(*File, It);
		}
	}

	// Save containers
	for (auto It = Properties.GetIterator(); It.IsValid(); ++It)
	{
		if (It->IsMap())
		{
			if (bNeedsSeparator)
				FStreamUtil::WriteNewLine(File);
			else
				bNeedsSeparator = true;

			FStreamUtil::WriteLine(*File, "[" + It.GetKey() + "]");

			for (auto PropertyIt = It->GetMap().GetIterator(); PropertyIt.IsValid(); ++PropertyIt)
				WriteProperty(*File, PropertyIt);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ReadBinaryProperty
// Description:	N/A
// ----------------------------------------------------------------
static void ReadBinaryProperty(FReader& rStream, FProperty& rProperty)
{
	int32 Type;
	rStream.ReadLE(Type);
	rProperty.m_Type = (FProperty::LType)Type;

	switch (rProperty.m_Type)
	{
	case FProperty::T_BOOL:
	{
		int8 Value;
		rStream.ReadLE(Value);
		rProperty.m_Value_Bool = Value != 0;
		break;
	}
	case FProperty::T_INT32:
		rStream.ReadLE(rProperty.m_Value_Int32);
		break;
	case FProperty::T_INT64:
		rStream.ReadLE(rProperty.m_Value_Int64);
		break;
	case FProperty::T_FLOAT32:
		rStream.ReadLE(rProperty.m_Value_Float);
		break;
	case FProperty::T_VEC2:
		rStream.ReadArrayLE(rProperty.m_Value_Vec2, 2);
		break;
	case FProperty::T_VEC3:
		rStream.ReadArrayLE(rProperty.m_Value_Vec3, 3);
		break;
	case FProperty::T_VEC4:
		rStream.ReadArrayLE(rProperty.m_Value_Vec4, 4);
		break;
	case FProperty::T_MAT4:
		rStream.ReadArrayLE(rProperty.m_Value_Mat4, 16);
		break;
	case FProperty::T_STRING:
	{
		int32 Length;
		rStream.ReadLE(Length);
		FString String;
		String.SetLength(Length);
		rStream.Read(String.GetPtr(), String.GetLength());
		rProperty.SetValue(String);
		break;
	}
	default:
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Function:	WriteBinaryProperty
// Description:	N/A
// ----------------------------------------------------------------
static void WriteBinaryProperty(FWriter& rStream, const FProperty& Property)
{
	const FProperty::LType Type = Property.GetType();
	rStream.WriteLE<int32>(Type);

	switch (Type)
	{
	case FProperty::T_BOOL:
		rStream.WriteLE<int8>(Property.m_Value_Bool);
		break;
	case FProperty::T_INT32:
		rStream.WriteLE(Property.m_Value_Int32);
		break;
	case FProperty::T_INT64:
		rStream.WriteLE(Property.m_Value_Int64);
		break;
	case FProperty::T_FLOAT32:
		rStream.WriteLE(Property.m_Value_Float);
		break;
	case FProperty::T_VEC2:
		rStream.WriteArrayLE(Property.m_Value_Vec2, 2);
		break;
	case FProperty::T_VEC3:
		rStream.WriteArrayLE(Property.m_Value_Vec3, 3);
		break;
	case FProperty::T_VEC4:
		rStream.WriteArrayLE(Property.m_Value_Vec4, 4);
		break;
	case FProperty::T_MAT4:
		rStream.WriteArrayLE(Property.m_Value_Mat4, 16);
		break;
	case FProperty::T_STRING:
	{
		const int Length = FStringTools::Length(Property.m_Value_pString);
		rStream.WriteLE<int32>(Length);
		rStream.Write(Property.m_Value_pString, Length);
		break;
	}
	default:
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Function:	ReadBinaryPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static void ReadBinaryPropertyValue(FReader& rStream, FPropertyMapValue<T>& rValue)
{
	int16 nCount;
	rStream.ReadLE(nCount);

	if (nCount == -1)
	{
		// Map
		FPropertyMap<T>* pMap = new FPropertyMap<T>;
		FPropertyUtil::ReadBinary(rStream, *pMap);
		rValue = FPropertyMapValue<T>(pMap);
	}
	else if (nCount == 0)
	{
		// Property
		FProperty* pProperty = new FProperty;
		ReadBinaryProperty(rStream, *pProperty);
		rValue = FPropertyMapValue<T>(pProperty);
	}
	else
	{
		// Array
		F_ASSERT(nCount > 0);

		FPropertyMapValue<T>* pArray = new FPropertyMapValue<T> [nCount];

		for (int i = 0; i < nCount; i++)
			ReadBinaryPropertyValue(rStream, pArray[i]);

		rValue = FPropertyMapValue<T>(pArray, nCount);
	}
}

// ----------------------------------------------------------------
// Function:	WriteBinaryPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static void WriteBinaryPropertyValue(FWriter& rStream, const FPropertyMapValue<T>& Value)
{
	if (Value.IsMap())
	{
		rStream.WriteLE<int16>(-1); // Magic for a container
		FPropertyUtil::WriteBinary(rStream, Value.GetMap());
	}
	else if (Value.IsProperty())
	{
		rStream.WriteLE<int16>(0); // Magic for a property
		WriteBinaryProperty(rStream, Value.GetProperty());
	}
	else if (Value.IsArray())
	{
		const auto pNodes = Value.GetArray();
		const auto nNodes = Value.GetArrayLength();

		// Write number of nodes
		rStream.WriteLE(int16(nNodes));

		for (int i = 0; i < nNodes; i++)
			WriteBinaryPropertyValue(rStream, pNodes[i]);
	}
}

// ----------------------------------------------------------------
// Function:	ReadBinary
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUtil::ReadBinary(FReader& rStream, FPropertyMapHashKey& rProperties)
{
	if (!rStream.IsReady())
		return false;

	rProperties.Clear();

	// Read number of values
	int32 nValues;
	rStream.ReadLE(nValues);

	// Read values
	for (int i = 0; i < nValues; i++)
	{
		uint32 Key;
		rStream.ReadLE(Key);

		FPropertyMapHashKey::LValueType Value;
		ReadBinaryPropertyValue(rStream, Value);

		rProperties.SetValue(FHashKey(Key), Value);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	WriteBinary
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteBinary(FWriter& rStream, const FPropertyMapHashKey& Properties)
{
	if (!rStream.IsReady())
		return false;

	// Write number of values
	rStream.WriteLE<int32>(Properties.GetNumValues());

	// Write values
	for (auto It = Properties.GetIterator(); It.IsValid(); ++It)
	{
		rStream.WriteLE(It.GetKey().GetHash());
		WriteBinaryPropertyValue(rStream, *It);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	WriteText
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteText(const FString& Filename, const FPropertyMapStringKey& Map, int Indentation)
{
	auto Writer = FVirtualFileSystem::OpenWrite(Filename);
	if (Writer != nullptr)
		return WriteText(Writer, Map, Indentation);
	else
		return false;
}

// ----------------------------------------------------------------
// Function:	WriteText
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteText(FWriter& rStream, const FPropertyMapStringKey& Map, int Indentation)
{
	if (!rStream.IsReady())
		return false;

	FString ValueStr;

	for (auto It = Map.GetIterator(); It.IsValid();)
	{
		// Write key
		WriteNewLine(rStream, Indentation);
		WriteTextString(rStream, It.GetKey());
		FStreamUtil::WriteString(rStream, ": ");

		// Write value
		WriteTextPropertyValue(rStream, *It, Indentation);

		// Write command and extra newline
		const bool bWroteMap = It->IsMap();

		++It;
		if (It.IsValid())
		{
			FStreamUtil::WriteString(rStream, ",");
			if (bWroteMap)
				FStreamUtil::WriteString(rStream, "\n");
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	WriteTextPropertyValue
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteTextPropertyValue(FWriter& rStream, const FPropertyMapValue<FStringKey>& Value, int Indentation)
{
	if (Value.IsProperty())
	{
		const FProperty& Property = Value.GetProperty();

		// String is the default type so don't write it
		if (Property.GetType() != FProperty::T_STRING)
		{
			FStreamUtil::WriteString(rStream, Property.GetTypeAsString());
			FStreamUtil::WriteString(rStream, " ");
		}

		FString ValueStr;
		F_VERIFY(Property.GetValueAsString(ValueStr));

		WriteTextString(rStream, ValueStr);
	}
	else if (Value.IsArray())
	{
		const auto* pArray = Value.GetArray();
		const int nArrayLength = Value.GetArrayLength();

		FStreamUtil::WriteString(rStream, "[");

		for (int i = 0; i < nArrayLength; i++)
		{
			WriteNewLine(rStream, Indentation + 1);
			WriteTextPropertyValue(rStream, pArray[i], Indentation + 1);

			if (i < nArrayLength - 1)
				FStreamUtil::WriteString(rStream, ",");
		}

		WriteNewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "]");
	}
	else if (Value.IsMap())
	{
		FStreamUtil::WriteString(rStream, "{");

		WriteText(rStream, Value.GetMap(), Indentation + 1);

		WriteNewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "}");
	}
}

// ----------------------------------------------------------------
// Function:	WriteTextString
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteTextString(FWriter& rStream, const FString& String)
{
	FString Escaped;
	Escaped.Reserve(String.GetLength() + 2);

	Escaped += '"';
	for (const char Char : String)
	{
		if (Char == '"' || Char == '\\')
			Escaped += '\\';

		Escaped += Char;
	}
	Escaped += '"';

	FStreamUtil::WriteString(rStream, Escaped);
}

// ----------------------------------------------------------------
// Function:	WriteNewLine
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteNewLine(FWriter& rStream, int Indentation)
{
	FStreamUtil::WriteNewLine(rStream);

	for (int i = 0; i < Indentation; i++)
		FStreamUtil::WriteString(rStream, "\t");
}

// ----------------------------------------------------------------
// Function:	ReportError
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUtil::ReportError(FReader& rStream, const FString& Msg, int LineNumber)
{
	FLog::Error("%s(%i) : error : %s", rStream.GetSourceName().GetPtr(), LineNumber, Msg.GetPtr());
}
