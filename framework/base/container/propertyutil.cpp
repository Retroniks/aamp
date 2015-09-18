// ----------------------------------------------------------------
// File: propertyutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/stream/file.h>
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
static void ConvertStringToHashKeyNode(const FPropertyTreeStringKey::LNode& In, FPropertyTreeHashKey::LNode& rOut)
{
	if (In.IsProperty())
	{
		rOut = FPropertyTreeHashKey::LNode(new FProperty(In.GetProperty()));
	}
	else if (In.IsContainer())
	{
		FPropertyTreeHashKey* pContainer = new FPropertyTreeHashKey;
		FPropertyUtil::ConvertStringToHashKey(In.GetContainer(), *pContainer);
		rOut = FPropertyTreeHashKey::LNode(pContainer);
	}
	else if (In.IsArray())
	{
		const auto pNodes = In.GetArray();
		const auto nNodes = In.GetArrayLength();
		auto pNodesCopy = new FPropertyTreeHashKey::LNode [nNodes];

		for (int i = 0; i < nNodes; i++)
			ConvertStringToHashKeyNode(pNodes[i], pNodesCopy[i]);

		rOut = FPropertyTreeHashKey::LNode(pNodesCopy, nNodes);
	}
}

// ----------------------------------------------------------------
// Function:	ConvertStringToHashKey
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::ConvertStringToHashKey(const FPropertyTreeStringKey& In, FPropertyTreeHashKey& rOut)
{
	rOut.Clear();

	for (auto It = In.GetIterator(); It; ++It)
	{
		FPropertyTreeHashKey::LNode Node;
		ConvertStringToHashKeyNode(*It, Node);
		rOut.SetNode(It.GetKey(), Node);
	}
}

// ----------------------------------------------------------------
// Name:		ConvertHashToStringKeyNode
// Description: N/A
// ----------------------------------------------------------------
static void ConvertHashToStringKeyNode(const FPropertyTreeHashKey::LNode& In, FPropertyTreeStringKey::LNode& rOut)
{
	if (In.IsProperty())
	{
		rOut = FPropertyTreeStringKey::LNode(new FProperty(In.GetProperty()));
	}
	else if (In.IsContainer())
	{
		FPropertyTreeStringKey* pContainer = new FPropertyTreeStringKey;
		FPropertyUtil::ConvertHashToStringKey(In.GetContainer(), *pContainer);
		rOut = FPropertyTreeStringKey::LNode(pContainer);
	}
	else if (In.IsArray())
	{
		const auto pNodes = In.GetArray();
		const auto nNodes = In.GetArrayLength();
		auto pNodesCopy = new FPropertyTreeStringKey::LNode [nNodes];

		for (int i = 0; i < nNodes; i++)
			ConvertHashToStringKeyNode(pNodes[i], pNodesCopy[i]);

		rOut = FPropertyTreeStringKey::LNode(pNodesCopy, nNodes);
	}
}

// ----------------------------------------------------------------
// Name:		ConvertHashToStringKey
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::ConvertHashToStringKey(const FPropertyTreeHashKey& In, FPropertyTreeStringKey& rOut)
{
	rOut.Clear();

	FString Key;

	for (auto It = In.GetIterator(); It; ++It)
	{
		Key.Format("%x", (uint)It.GetKey());

		FPropertyTreeStringKey::LNode Node;
		ConvertHashToStringKeyNode(*It, Node);
		rOut.SetNode(Key, Node);
	}
}

// ----------------------------------------------------------------
// Name:		ReadINI
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::ReadINI(const FString& Filename, FPropertyTreeStringKey& rProperties)
{
	FBlockFileReader File(Filename);
	if (!File.IsReady())
		return false;

	rProperties.Clear();

	FPropertyTreeStringKey* pSection = nullptr;

	LScanner Scanner;
	FString SectionName;

	while (Scanner.ParseNext(File))
	{
		LToken Token = Scanner.IdentifyToken(true);

		switch (Token)
		{
			case T_IDENTIFIER:
			{
				const bool bSection = Scanner.GetOutput()[0] == '[';
				if (bSection)
				{
					// Use entire line as key so we include spaces
					SectionName = Scanner.GetOutput();
					Scanner.ParseNextLine(File);
					if (Scanner.GetOutput().IsNonEmpty())
					{
						SectionName += ' ';
						SectionName += Scanner.GetOutput();
					}

					if (SectionName.GetLast() != ']')
					{
						ReportError(File, "invalid section syntax, last character must be ]", Scanner.GetLineNumber());
						return false;
					}

					// Remove section markers
					SectionName.RemoveAt(0);
					SectionName.PopBack();

					pSection = &rProperties.GetContainer(SectionName);
				}
				break;
			}

			case T_ASSIGN_OPERATOR:
			{
				FPropertyTreeStringKey* pContainer = pSection ? pSection : &rProperties;
		 		FProperty& rProperty = pContainer->GetProperty(Scanner.GetOutputPrev());
				Scanner.ParseNextLine(File);
				rProperty.SetValue(Scanner.GetOutput());
				break;
			}
			
			default:
				break;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		WriteINI
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteINI(const FString& Filename, const FPropertyTreeStringKey& Properties)
{
	const auto WriteProperty = [](FBlockFileWriter& rFile, const FPropertyTreeStringKey::LConstNodeIterator& It)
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
		if (It->IsContainer())
		{
			FStreamUtil::WriteLine(File, "[" + It.GetKey() + "]");

			for (auto PropertyIt = It->GetContainer().GetIterator(); PropertyIt; ++PropertyIt)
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
// Name:		ReadBinaryPropertyNode
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
static void ReadBinaryPropertyNode(FInputStream& rStream, FPropertyNode<T>& rPropertyNode)
{
	const int16 nCount = rStream.ReadLE<int16>();

	if (nCount == -1)
	{
		// Container
		FPropertyTree<T>* pContainer = new FPropertyTree<T>;
		FPropertyUtil::ReadBinary(rStream, *pContainer);
		rPropertyNode = FPropertyNode<T>(pContainer);
	}
	else if (nCount == 0)
	{
		// Property
		FProperty* pProperty = new FProperty;
		ReadBinaryProperty(rStream, *pProperty);
		rPropertyNode = FPropertyNode<T>(pProperty);
	}
	else
	{
		// Array
		F_ASSERT(nCount > 0);

		FPropertyNode<T>* pArray = new FPropertyNode<T> [nCount];

		for (int i = 0; i < nCount; i++)
			ReadBinaryPropertyNode(rStream, pArray[i]);

		rPropertyNode = FPropertyNode<T>(pArray, nCount);
	}
}

// ----------------------------------------------------------------
// Name:		WriteBinaryPropertyNode
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
static void WriteBinaryPropertyNode(FOutputStream& rStream, const FPropertyNode<T>& PropertyNode)
{
	if (PropertyNode.IsContainer())
	{
		rStream.WriteLE<int16>(-1); // Magic for a container
		FPropertyUtil::WriteBinary(rStream, PropertyNode.GetContainer());
	}
	else if (PropertyNode.IsProperty())
	{
		rStream.WriteLE<int16>(0); // Magic for a property
		WriteBinaryProperty(rStream, PropertyNode.GetProperty());
	}
	else if (PropertyNode.IsArray())
	{
		const auto pNodes = PropertyNode.GetArray();
		const auto nNodes = PropertyNode.GetArrayLength();

		// Write number of nodes
		rStream.WriteLE<int16>(nNodes);

		for (int i = 0; i < nNodes; i++)
			WriteBinaryPropertyNode(rStream, pNodes[i]);
	}
}

// ----------------------------------------------------------------
// Name:		ReadBinary
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::ReadBinary(FInputStream& rStream, FPropertyTreeHashKey& rProperties)
{
	if (!rStream.IsReady())
		return false;

	rProperties.Clear();

	// Read number of properties and containers
	const int32 nNodes = rStream.ReadLE<int32>();

	// Read nodes
	for (int i = 0; i < nNodes; i++)
	{
		const uint32 Key = rStream.ReadLE<uint32>();

		FPropertyTreeHashKey::LNode Node;
		ReadBinaryPropertyNode(rStream, Node);

		rProperties.SetNode(Key, Node);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		WriteBinary
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteBinary(FOutputStream& rStream, const FPropertyTreeHashKey& Properties)
{
	if (!rStream.IsReady())
		return false;

	// Write number of properties and containers
	rStream.Write<int32>(Properties.GetNumNodes());

	// Write property nodes
	for (auto It = Properties.GetIterator(); It; ++It)
	{
		rStream.WriteLE<uint32>(It.GetKey());
		WriteBinaryPropertyNode(rStream, *It);
	}

	return true;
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
