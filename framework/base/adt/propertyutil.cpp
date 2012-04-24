// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertyutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/base.h>
#include <framework/base/io/file.h>
#include "propertyutil.h"

uint32 FPropertyUtil::ms_SequentialKey = 0;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseNext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPropertyUtil::LScanner::ParseNext(FInputStream& rStream)
{
	bool bQuotation = false;
	bool bIgnoreTokens = false;

	m_OutputPrev = m_Output;
	m_Output.Clear();

	const FString& CommendStart = "/*";
	const FString& CommendEnd	= "*/";
	const FString& LineComment	= "//";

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseNextLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPropertyUtil::LScanner::ParseNextLine(FInputStream& rStream)
{
	m_OutputPrev = m_Output;
	m_Output = m_Line.GetSubString(m_iChar);
	m_Output.Trim();
	m_Line.Clear();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IdentifyToken
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyUtil::LToken FPropertyUtil::LScanner::IdentifyToken(bool bIniFile) const
{
	if (bIniFile)
	{
		if (m_Output[0] == '=')
			return T_ASSIGN_OPERATOR;
		return T_IDENTIFIER;
	}

	if (m_Output[0] == '{')
		return T_CURLYBRACKET_BEGIN;
	if (m_Output[0] == '}')
		return T_CURLYBRACKET_END;
	if (m_Output[0] == '=')
		return T_ASSIGN_OPERATOR;
	if (m_Output[0] == '"')
		return T_PROPERTY_VALUE;
	if (m_Output == "container" || m_Output == "child")
		return T_CONTAINER;
	if (m_Output == "join")
		return T_JOIN;
	if (FProperty::GetTypeFromString(m_Output) != FProperty::T_UNASSIGNED)
		return T_PROPERTY_TYPE;

	return T_IDENTIFIER;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FPropertyUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyUtil::FPropertyUtil()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FPropertyUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FPropertyUtil::~FPropertyUtil()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadText_ReportError
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::LoadText_ReportError(FInputStream& rStream, const FString& Msg, int LineNumber)
{
	FString ErrorString;
	ErrorString.Format("%s(%i) : error : %s\n", rStream.GetDebugName().GetPtr(), LineNumber + 1, Msg.GetPtr());

	FTraceMessage(ErrorString.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SaveText_NewLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::SaveText_NewLine(FOutputStream& rStream, int Indentation)
{
	FStreamUtil::WriteNewLine(rStream);

	for (int i = 0; i < Indentation; i++)
		FStreamUtil::WriteString(rStream, "\t");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadINI
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPropertyUtil::LoadINI(FInputStream& rStream, FPropertyTreeStringKey& rProperties)
{
	if (!rStream.IsReady())
		return false;

	rProperties.Clear();

	FPropertyTreeStringKey* pSection = 0x0;

	LScanner Scanner;
	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;

	int LineNumber = 0;
	int ExpectedTokens = T_IDENTIFIER;

	while (Scanner.ParseNext(rStream))
	{
		Token = Scanner.IdentifyToken(true);

		switch (Token)
		{
			case T_IDENTIFIER:
			{
				bool bSection = Scanner.GetOutput()[0] == '[';
				if (bSection)
				{
					FString SectionName = Scanner.GetOutput();
					SectionName.RemoveAll('[');
					SectionName.RemoveAll(']');

					pSection = &rProperties.GetContainer(SectionName);
					ExpectedTokens = T_IDENTIFIER;
				}
				break;
			}

			case T_ASSIGN_OPERATOR:
			{
				FPropertyTreeStringKey* pTree = pSection ? pSection : &rProperties;
		 		FProperty* pProperty = &pTree->GetProperty(Scanner.GetOutputPrev());
				Scanner.ParseNextLine(rStream);
				pProperty->SetValue(Scanner.GetOutput());
				ExpectedTokens = T_IDENTIFIER;
				break;
			}
		}

		LastToken = Token;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SaveINI
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPropertyUtil::SaveINI(FOutputStream& rStream, const FPropertyTreeStringKey& Properties)
{
	if (!rStream.IsReady())
		return false;

	FString Value;
	FPropertyTreeStringKey::LConstContainerIterator ContainerIt = Properties.GetContainerIterator();

	// Save root properties
	FPropertyTreeStringKey::LConstPropertyIterator PropertyIt = Properties.GetPropertyIterator();
	while (PropertyIt.IsValid())
	{
		bool bValueOK = (*PropertyIt)->GetValueAsString(Value);
		F_ASSERT(bValueOK);

		FStreamUtil::WriteString(rStream, PropertyIt.GetKey());
		FStreamUtil::WriteString(rStream, "=");
		FStreamUtil::WriteString(rStream, Value);
		FStreamUtil::WriteNewLine(rStream);

		++PropertyIt;
	}

	// Save containers
	while (ContainerIt.IsValid())
	{
		FStreamUtil::WriteLine(rStream, "[" + ContainerIt.GetKey() + "]");

		FPropertyTreeStringKey::LPropertyIterator PropertyIt = (*ContainerIt)->GetPropertyIterator();
		while (PropertyIt.IsValid())
		{
			bool bValueOK = (*PropertyIt)->GetValueAsString(Value);
			F_ASSERT(bValueOK);

			FStreamUtil::WriteString(rStream, PropertyIt.GetKey());
			FStreamUtil::WriteString(rStream, "=");
			FStreamUtil::WriteString(rStream, Value);
			FStreamUtil::WriteNewLine(rStream);

			++PropertyIt;
		}

		FStreamUtil::WriteNewLine(rStream);

		++ContainerIt;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPropertyUtil::LoadBinary(FInputStream& rStream, FPropertyTreeHashKey& rProperties)
{
	if (!rStream.IsReady())
		return false;

	rProperties.Clear();

	int32 nProperties = rStream.ReadLE<int32>();
	int32 nContainers = rStream.ReadLE<int32>();

	for (int i = 0; i < nProperties; i++)
	{
		int32 Key = rStream.ReadLE<int32>();

		FProperty* pProperty = &rProperties.GetProperty(Key);
		LoadBinaryProperty(rStream, pProperty);
	}

	for (int i = 0; i < nContainers; i++)
	{
		int32 Key = rStream.ReadLE<int32>();

		FPropertyTreeHashKey *pProp = &rProperties.GetContainer(Key);
		LoadBinary(rStream, *pProp);
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SaveBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FPropertyUtil::SaveBinary(FOutputStream& rStream, const FPropertyTreeHashKey& Properties)
{
	if (!rStream.IsReady())
		return false;

	FPropertyTreeHashKey::LConstPropertyIterator PropertyIt;
	FPropertyTreeHashKey::LConstContainerIterator ContainerIt;

	rStream.Write<int32>(Properties.GetNumProperties());
	rStream.Write<int32>(Properties.GetNumContainers());

	for (PropertyIt = Properties.GetPropertyIterator(); PropertyIt; ++PropertyIt)
	{
		rStream.WriteLE<int32>(PropertyIt.GetKey());
		SaveBinaryProperty(rStream, *PropertyIt);
	}

	for (ContainerIt = Properties.GetContainerIterator(); ContainerIt; ++ContainerIt)
	{
		rStream.WriteLE<int32>(ContainerIt.GetKey());
		SaveBinary(rStream, **ContainerIt);
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadBinaryProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::LoadBinaryProperty(FInputStream& rStream, FProperty* pProperty)
{
	pProperty->m_Type = (FProperty::LType)rStream.ReadLE<int32>();

	switch (pProperty->m_Type)
	{
		case FProperty::T_BOOL:
			pProperty->m_Value_Bool = rStream.ReadLE<int8>() != 0;
			break;
		case FProperty::T_INT32:
			pProperty->m_Value_Int = rStream.ReadLE<int32>();
			break;
		case FProperty::T_FLOAT32:
			rStream.ReadLE<fp32>(pProperty->m_Value_Float);
			break;
		case FProperty::T_VEC2:
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec2[0]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec2[1]);
			break;
		case FProperty::T_VEC3:
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec3[0]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec3[1]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec3[2]);
			break;
		case FProperty::T_VEC4:
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec4[0]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec4[1]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec4[2]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Vec4[3]);
			break;
		case FProperty::T_MAT4:
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[0]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[1]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[2]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[3]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[4]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[5]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[6]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[7]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[8]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[9]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[10]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[11]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[12]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[13]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[14]);
			rStream.ReadLE<fp32>(pProperty->m_Value_Mat4[15]);
			break;
		case FProperty::T_STRING:
		{
			FString String;
			String.SetLength(rStream.ReadLE<int32>());
			rStream.Read(String.GetPtr(), String.GetLength());
			pProperty->SetValue(String);
			break;
		}
		default:
			F_BREAKPOINT;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SaveBinaryProperty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::SaveBinaryProperty(FOutputStream& rStream, const FProperty* pProperty)
{
	FProperty::LType Type = pProperty->GetType();

	rStream.WriteLE<int32>(Type);

	switch (Type)
	{
		case FProperty::T_BOOL:
			rStream.WriteLE<int8>(pProperty->m_Value_Bool);
			break;
		case FProperty::T_INT32:
			rStream.WriteLE<int32>(pProperty->m_Value_Int);
			break;
		case FProperty::T_FLOAT32:
			rStream.WriteLE<fp32>(pProperty->m_Value_Float);
			break;
		case FProperty::T_VEC2:
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec2[0]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec2[1]);
			break;
		case FProperty::T_VEC3:
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec3[0]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec3[1]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec3[2]);
			break;
		case FProperty::T_VEC4:
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec4[0]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec4[1]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec4[2]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Vec4[3]);
			break;
		case FProperty::T_MAT4:
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[0]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[1]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[2]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[3]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[4]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[5]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[6]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[7]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[8]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[9]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[10]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[11]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[12]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[13]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[14]);
			rStream.WriteLE<fp32>(pProperty->m_Value_Mat4[15]);
			break;
		case FProperty::T_STRING:
		{
			int Len = FStrLength(pProperty->m_Value_pString);
			rStream.WriteLE<int32>(Len);
			rStream.Write(pProperty->m_Value_pString, Len);
			break;
		}
		default:
			F_BREAKPOINT;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConvertStringToHashKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::ConvertStringToHashKey(const FPropertyTreeStringKey& In, FPropertyTreeHashKey& rOut)
{
	rOut.Clear();

	FPropertyTreeStringKey::LConstPropertyIterator PropertyIt = In.GetPropertyIterator();
	while (PropertyIt)
	{
		rOut.SetProperty(PropertyIt.GetKey(), **PropertyIt);
		++PropertyIt;
	}

	FPropertyTreeStringKey::LConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt)
	{
		FPropertyTreeHashKey *pPC = FNew FPropertyTreeHashKey;
		rOut.SetContainer(ContainerIt.GetKey(), pPC);

		ConvertStringToHashKey(**ContainerIt, *pPC);

		++ContainerIt;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ConvertHashToStringKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::ConvertHashToStringKey(const FPropertyTreeHashKey& In, FPropertyTreeStringKey& rOut)
{
	rOut.Clear();

	FString Key;

	FPropertyTreeHashKey::LConstPropertyIterator PropertyIt = In.GetPropertyIterator();
	while (PropertyIt)
	{
		Key.Format("%x", (int)PropertyIt.GetKey());

		rOut.SetProperty(Key, **PropertyIt);
		++PropertyIt;
	}

	FPropertyTreeHashKey::LConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt)
	{
		Key.Format("%x", (int)ContainerIt.GetKey());

		FPropertyTreeStringKey* pPC = FNew FPropertyTreeStringKey;
		rOut.SetContainer(Key, pPC);

		ConvertHashToStringKey(**ContainerIt, *pPC);

		++ContainerIt;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GenerateSequentialKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FPropertyUtil::GenerateSequentialKey(FString& rResult)
{
	rResult.Format("%.8i", ms_SequentialKey++);
}
