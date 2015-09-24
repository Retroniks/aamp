// ----------------------------------------------------------------
// File: propertyutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/stream/file.h>
#include <framework/base/text/scanner_ini.h>
#include "propertyutil.h"
#include "propertytree.h"

uint32 FPropertyUtil::ms_SequentialKey = 0;

// ----------------------------------------------------------------
// Function:	ParseNext
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::LScanner::ParseNext(FInputStream& rStream)
{
	bool bQuotation = false;
	bool bIgnoreTokens = false;

	m_OutputPrev = m_Output;
	m_Output.Clear();

	const FString CommendStart	= "/*";
	const FString CommendEnd	= "*/";
	const FString LineComment	= "//";

	do
	{
		// End comment block
		if (m_Output.BeginsWith(CommendEnd))
			bIgnoreTokens = false;

		// No spaces
		while (m_iChar < m_Line.GetLength() && (m_Line[m_iChar] == ' ' || m_Line[m_iChar] == '\t'))
			m_iChar++;

		// Read a new line?
		while (m_iChar >= m_Line.GetLength())
		{
			if (rStream.IsEOF())
				return false;

			FStreamUtil::ReadLine(rStream, m_Line);

			m_iChar = 0;
			m_LineNumber++;

			// Remove m_Line Comments
			int CommentPos = m_Line.Find(LineComment);

			if (CommentPos != -1)
				m_Line.SetLength(CommentPos);

			while (m_iChar < m_Line.GetLength() && (m_Line[m_iChar] == ' ' || m_Line[m_iChar] == '\t'))
				m_iChar++;
		}

		F_ASSERT(m_iChar < m_Line.GetLength());

		m_Output.Clear();

		switch (m_Line[m_iChar])
		{
			case '{':
			case '}':
			case '=':
				m_Output += m_Line[m_iChar++];
				break;

			default:
				while (m_iChar < m_Line.GetLength() && (bQuotation || (
				        m_Line[m_iChar] != '=' &&
				        m_Line[m_iChar] != '{' &&
				        m_Line[m_iChar] != '}' &&
				        m_Line[m_iChar] != ' ' &&
				        m_Line[m_iChar] != '\t')))
				{
					char Char = m_Line[m_iChar++];

					if (Char == '"')
						bQuotation = !bQuotation;

					m_Output += Char;
				}
		}

		// Begin comment block
		if (m_Output.BeginsWith(CommendStart))
			bIgnoreTokens = true;
	}
	while (bIgnoreTokens);

	return true;
}

// ----------------------------------------------------------------
// Function:	ParseNextLine
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::LScanner::ParseNextLine(FInputStream& rStream)
{
	m_OutputPrev = m_Output;
	m_Output = m_Line.GetSubstring(m_iChar);
	m_Output.Trim();
	m_Line.Clear();
	return true;
}

// ----------------------------------------------------------------
// Function:	IdentifyToken
// Description: N/A
// ----------------------------------------------------------------
FPropertyUtil::LToken FPropertyUtil::LScanner::IdentifyToken(bool bINIFile) const
{
	if (bINIFile)
	{
		if (m_Output[0] == '=')
			return T_ASSIGN_OPERATOR;
		return T_IDENTIFIER;
	}

	if (m_Output[0] == '{')
		return T_CURLYBRACKET_BEGIN;
	if (m_Output[0] == '}')
		return T_CURLYBRACKET_END;
	if (m_Output[0] == '[')
		return T_ARRAY_BEGIN;
	if (m_Output[0] == ']')
		return T_ARRAY_END;
	if (m_Output[0] == '=')
		return T_ASSIGN_OPERATOR;
	if (m_Output[0] == '"')
		return T_VALUE;
	if (m_Output == "struct")
		return T_STRUCT;
	if (m_Output == "join")
		return T_JOIN;
	if (FProperty::GetTypeFromString(m_Output) != FProperty::T_UNASSIGNED)
		return T_DATATYPE;

	return T_IDENTIFIER;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FPropertyUtil
// Description: N/A
// ----------------------------------------------------------------
FPropertyUtil::FPropertyUtil()
{
}

// ----------------------------------------------------------------
// Function:	~FPropertyUtil
// Description: N/A
// ----------------------------------------------------------------
FPropertyUtil::~FPropertyUtil()
{
}

// ----------------------------------------------------------------
// Function:	ConvertStringToHashKeyNode
// Description: N/A
// ----------------------------------------------------------------
static void ConvertStringToHashKeyNode(const FPropertyMapStringKey::LValue& In, FPropertyMapHashKey::LValue& rOut)
{
	if (In.IsProperty())
	{
		rOut = FPropertyMapHashKey::LValue(new FProperty(In.GetProperty()));
	}
	else if (In.IsMap())
	{
		FPropertyMapHashKey* pMap = new FPropertyMapHashKey;
		FPropertyUtil::ConvertStringToHashKey(In.GetMap(), *pMap);
		rOut = FPropertyMapHashKey::LValue(pMap);
	}
	else if (In.IsArray())
	{
		const auto pNodes = In.GetArray();
		const auto nNodes = In.GetArrayLength();
		auto pNodesCopy = new FPropertyMapHashKey::LValue [nNodes];

		for (int i = 0; i < nNodes; i++)
			ConvertStringToHashKeyNode(pNodes[i], pNodesCopy[i]);

		rOut = FPropertyMapHashKey::LValue(pNodesCopy, nNodes);
	}
}

// ----------------------------------------------------------------
// Function:	ConvertStringToHashKey
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::ConvertStringToHashKey(const FPropertyMapStringKey& In, FPropertyMapHashKey& rOut)
{
	rOut.Clear();

	for (auto It = In.GetIterator(); It; ++It)
	{
		FPropertyMapHashKey::LValue Node;
		ConvertStringToHashKeyNode(*It, Node);
		rOut.SetValue(It.GetKey(), Node);
	}
}

// ----------------------------------------------------------------
// Name:		ConvertHashToStringKeyNode
// Description: N/A
// ----------------------------------------------------------------
static void ConvertHashToStringKeyNode(const FPropertyMapHashKey::LValue& In, FPropertyMapStringKey::LValue& rOut)
{
	if (In.IsProperty())
	{
		rOut = FPropertyMapStringKey::LValue(new FProperty(In.GetProperty()));
	}
	else if (In.IsMap())
	{
		FPropertyMapStringKey* pMap = new FPropertyMapStringKey;
		FPropertyUtil::ConvertHashToStringKey(In.GetMap(), *pMap);
		rOut = FPropertyMapStringKey::LValue(pMap);
	}
	else if (In.IsArray())
	{
		const auto pNodes = In.GetArray();
		const auto nNodes = In.GetArrayLength();
		auto pNodesCopy = new FPropertyMapStringKey::LValue [nNodes];

		for (int i = 0; i < nNodes; i++)
			ConvertHashToStringKeyNode(pNodes[i], pNodesCopy[i]);

		rOut = FPropertyMapStringKey::LValue(pNodesCopy, nNodes);
	}
}

// ----------------------------------------------------------------
// Name:		ConvertHashToStringKey
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::ConvertHashToStringKey(const FPropertyMapHashKey& In, FPropertyMapStringKey& rOut)
{
	rOut.Clear();

	FString Key;

	for (auto It = In.GetIterator(); It; ++It)
	{
		Key.Format("%x", (uint)It.GetKey());

		FPropertyMapStringKey::LValue Node;
		ConvertHashToStringKeyNode(*It, Node);
		rOut.SetValue(Key, Node);
	}
}


// ----------------------------------------------------------------
// Name:		ParseINI
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::ParseINI(const FString& Filename, FPropertyMapStringKey& rProperties)
{
	FBlockFileReader File(Filename);
	if (!File.IsReady())
		return false;

	rProperties.Clear();

	FString TokenString;
	FScanner_INI Scanner(File);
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
// Name:		WriteINI
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteINI(const FString& Filename, const FPropertyMapStringKey& Properties)
{
	const auto WriteProperty = [](FBlockFileWriter& rFile, const FPropertyMapStringKey::LConstValueIterator& It)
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

	FBlockFileWriter File(Filename);
	if (!File.IsReady())
		return false;

	// Save root properties
	for (auto It = Properties.GetIterator(); It; ++It)
		WriteProperty(File, It);

	// Save containers
	for (auto It = Properties.GetIterator(); It; ++It)
	{
		if (It->IsMap())
		{
			FStreamUtil::WriteLine(File, "[" + It.GetKey() + "]");

			for (auto PropertyIt = It->GetMap().GetIterator(); PropertyIt; ++PropertyIt)
				WriteProperty(File, PropertyIt);

			FStreamUtil::WriteNewLine(File);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		ReadBinaryProperty
// Description: N/A
// ----------------------------------------------------------------
static void ReadBinaryProperty(FInputStream& rStream, FProperty& rProperty)
{
	rProperty.m_Type = (FProperty::LType)rStream.ReadLE<int32>();

	switch (rProperty.m_Type)
	{
	case FProperty::T_BOOL:
		rProperty.m_Value_Bool = rStream.ReadLE<int8>() != 0;
		break;
	case FProperty::T_INT32:
		rProperty.m_Value_Int32 = rStream.ReadLE<int32>();
		break;
	case FProperty::T_INT64:
		rProperty.m_Value_Int64 = rStream.ReadLE<int64>();
		break;
	case FProperty::T_FLOAT32:
		rStream.ReadLE<fp32>(rProperty.m_Value_Float);
		break;
	case FProperty::T_VEC2:
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec2[0]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec2[1]);
		break;
	case FProperty::T_VEC3:
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec3[0]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec3[1]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec3[2]);
		break;
	case FProperty::T_VEC4:
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec4[0]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec4[1]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec4[2]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Vec4[3]);
		break;
	case FProperty::T_MAT4:
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[0]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[1]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[2]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[3]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[4]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[5]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[6]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[7]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[8]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[9]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[10]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[11]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[12]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[13]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[14]);
		rStream.ReadLE<fp32>(rProperty.m_Value_Mat4[15]);
		break;
	case FProperty::T_STRING:
	{
		FString String;
		String.SetLength(rStream.ReadLE<int32>());
		rStream.Read(String.GetPtr(), String.GetLength());
		rProperty.SetValue(String);
		break;
	}
	default:
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Name:		WriteBinaryProperty
// Description: N/A
// ----------------------------------------------------------------
static void WriteBinaryProperty(FOutputStream& rStream, const FProperty& Property)
{
	FProperty::LType Type = Property.GetType();

	rStream.WriteLE<int32>(Type);

	switch (Type)
	{
	case FProperty::T_BOOL:
		rStream.WriteLE<int8>(Property.m_Value_Bool);
		break;
	case FProperty::T_INT32:
		rStream.WriteLE<int32>(Property.m_Value_Int32);
		break;
	case FProperty::T_INT64:
		rStream.WriteLE<int64>(Property.m_Value_Int64);
		break;
	case FProperty::T_FLOAT32:
		rStream.WriteLE<fp32>(Property.m_Value_Float);
		break;
	case FProperty::T_VEC2:
		rStream.WriteLE<fp32>(Property.m_Value_Vec2[0]);
		rStream.WriteLE<fp32>(Property.m_Value_Vec2[1]);
		break;
	case FProperty::T_VEC3:
		rStream.WriteLE<fp32>(Property.m_Value_Vec3[0]);
		rStream.WriteLE<fp32>(Property.m_Value_Vec3[1]);
		rStream.WriteLE<fp32>(Property.m_Value_Vec3[2]);
		break;
	case FProperty::T_VEC4:
		rStream.WriteLE<fp32>(Property.m_Value_Vec4[0]);
		rStream.WriteLE<fp32>(Property.m_Value_Vec4[1]);
		rStream.WriteLE<fp32>(Property.m_Value_Vec4[2]);
		rStream.WriteLE<fp32>(Property.m_Value_Vec4[3]);
		break;
	case FProperty::T_MAT4:
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[0]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[1]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[2]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[3]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[4]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[5]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[6]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[7]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[8]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[9]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[10]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[11]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[12]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[13]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[14]);
		rStream.WriteLE<fp32>(Property.m_Value_Mat4[15]);
		break;
	case FProperty::T_STRING:
	{
		int Len = FStringTools::Length(Property.m_Value_pString);
		rStream.WriteLE<int32>(Len);
		rStream.Write(Property.m_Value_pString, Len);
		break;
	}
	default:
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Name:		ReadBinaryPropertyValue
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
static void ReadBinaryPropertyValue(FInputStream& rStream, FPropertyMapValue<T>& rValue)
{
	const int16 nCount = rStream.ReadLE<int16>();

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
// Name:		WriteBinaryPropertyValue
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
static void WriteBinaryPropertyValue(FOutputStream& rStream, const FPropertyMapValue<T>& Value)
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
		rStream.WriteLE<int16>(nNodes);

		for (int i = 0; i < nNodes; i++)
			WriteBinaryPropertyValue(rStream, pNodes[i]);
	}
}

// ----------------------------------------------------------------
// Name:		ReadBinary
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::ReadBinary(FInputStream& rStream, FPropertyMapHashKey& rProperties)
{
	if (!rStream.IsReady())
		return false;

	rProperties.Clear();

	// Read number of values
	const int32 nValues = rStream.ReadLE<int32>();

	// Read values
	for (int i = 0; i < nValues; i++)
	{
		const uint32 Key = rStream.ReadLE<uint32>();

		FPropertyMapHashKey::LValue Value;
		ReadBinaryPropertyValue(rStream, Value);

		rProperties.SetValue(Key, Value);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		WriteBinary
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteBinary(FOutputStream& rStream, const FPropertyMapHashKey& Properties)
{
	if (!rStream.IsReady())
		return false;

	// Write number of values
	rStream.Write<int32>(Properties.GetNumNodes());

	// Write values
	for (auto It = Properties.GetIterator(); It; ++It)
	{
		rStream.WriteLE<uint32>(It.GetKey());
		WriteBinaryPropertyValue(rStream, *It);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	WriteText
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteText(const FString& Filename, const FPropertyMapStringKey& Map, int Indentation)
{
	FBlockFileWriter File(Filename);
	return WriteText(File, Map, Indentation);
}

// ----------------------------------------------------------------
// Function:	WriteText
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteText(FOutputStream& rStream, const FPropertyMapStringKey& Map, int Indentation)
{
	if (!rStream.IsReady())
		return false;

	FString ValueStr;
	bool bExtraNewline = false;

	for (auto It = Map.GetIterator(); It;)
	{
		// Write key
		WriteNewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "\"");
		FStreamUtil::WriteString(rStream, It.GetKey());
		FStreamUtil::WriteString(rStream, "\": ");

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
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteTextPropertyValue(FOutputStream& rStream, const FPropertyMapValue<FStringKey>& Value, int Indentation)
{
	if (Value.IsProperty())
	{
		const FProperty& Property = Value.GetProperty();

		// String is the default type so don't write it
		if (Property.GetType() != FProperty::T_STRING)
		{
			FStreamUtil::WriteString(rStream, Property.GetTypeAsString());
			FStreamUtil::WriteString(rStream, " \"");
		}
		else
			FStreamUtil::WriteString(rStream, "\"");

		FString ValueStr;
		F_VERIFY(Property.GetValueAsString(ValueStr));

		FStreamUtil::WriteString(rStream, ValueStr);
		FStreamUtil::WriteString(rStream, "\"");
	}
	else if (Value.IsArray())
	{
		const auto* pArray = Value.GetArray();
		const int nArrayLength = Value.GetArrayLength();
		const char* pTypeStr = pArray[0].GetProperty().GetTypeAsString();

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
// Function:	WriteNewLine
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteNewLine(FOutputStream& rStream, int Indentation)
{
	FStreamUtil::WriteNewLine(rStream);

	for (int i = 0; i < Indentation; i++)
		FStreamUtil::WriteString(rStream, "\t");
}

// ----------------------------------------------------------------
// Function:	ReportError
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::ReportError(FInputStream& rStream, const FString& Msg, int LineNumber)
{
	FLog::Error("%s(%i) : error : %s", rStream.GetDebugName().GetPtr(), LineNumber, Msg.GetPtr());
}
