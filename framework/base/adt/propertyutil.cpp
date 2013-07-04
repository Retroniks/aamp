// ----------------------------------------------------------------
// File: propertyutil.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/io/file.h>
#include "propertyutil.h"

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
	if (m_Output[0] == '=')
		return T_ASSIGN_OPERATOR;
	if (m_Output[0] == '"')
		return T_PROPERTY_VALUE;
	if (m_Output == "child")
		return T_CHILD;
	if (m_Output == "inherit")
		return T_INHERIT;
	if (m_Output == "inheritfile")
		return T_INHERIT_FILE;
	if (FProperty::GetTypeFromString(m_Output) != FProperty::T_UNASSIGNED)
		return T_PROPERTY_TYPE;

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
// Function:	ReportError
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::ReportError(FInputStream& rStream, const FString& Msg, int LineNumber)
{
	FString ErrorString;
	ErrorString.Format("%s(%i) : error : %s\n", rStream.GetDebugName().GetPtr(), LineNumber, Msg.GetPtr());

	FTraceMessage(ErrorString.GetPtr());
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
	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;

	int LineNumber = 0;
	int ExpectedTokens = T_IDENTIFIER;

	while (Scanner.ParseNext(File))
	{
		Token = Scanner.IdentifyToken(true);

		switch (Token)
		{
			case T_IDENTIFIER:
			{
				bool bSection = Scanner.GetOutput()[0] == '[';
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
					ExpectedTokens = T_IDENTIFIER;
				}
				break;
			}

			case T_ASSIGN_OPERATOR:
			{
				FPropertyTreeStringKey* pTree = pSection ? pSection : &rProperties;
		 		FProperty* pProperty = &pTree->GetProperty(Scanner.GetOutputPrev());
				Scanner.ParseNextLine(File);
				pProperty->SetValue(Scanner.GetOutput());
				ExpectedTokens = T_IDENTIFIER;
				break;
			}
		}

		LastToken = Token;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		WriteINI
// Description: N/A
// ----------------------------------------------------------------
bool FPropertyUtil::WriteINI(const FString& Filename, const FPropertyTreeStringKey& Properties)
{
	FBlockFileWriter File(Filename);
	if (!File.IsReady())
		return false;

	FString Value;
	FPropertyTreeStringKey::LConstContainerIterator ContainerIt = Properties.GetContainerIterator();

	// Save root properties
	{
		FPropertyTreeStringKey::LConstPropertyIterator PropertyIt = Properties.GetPropertyIterator();
		while (PropertyIt.IsValid())
		{
			bool bValueOK = (*PropertyIt)->GetValueAsString(Value);
			F_ASSERT(bValueOK);

			FStreamUtil::WriteString(File, PropertyIt.GetKey());
			FStreamUtil::WriteString(File, "=");
			FStreamUtil::WriteString(File, Value);
			FStreamUtil::WriteNewLine(File);

			++PropertyIt;
		}
	}

	// Save containers
	while (ContainerIt.IsValid())
	{
		FStreamUtil::WriteLine(File, "[" + ContainerIt.GetKey() + "]");

		FPropertyTreeStringKey::LPropertyIterator PropertyIt = (*ContainerIt)->GetPropertyIterator();
		while (PropertyIt.IsValid())
		{
			bool bValueOK = (*PropertyIt)->GetValueAsString(Value);
			F_ASSERT(bValueOK);

			FStreamUtil::WriteString(File, PropertyIt.GetKey());
			FStreamUtil::WriteString(File, "=");
			FStreamUtil::WriteString(File, Value);
			FStreamUtil::WriteNewLine(File);

			++PropertyIt;
		}

		FStreamUtil::WriteNewLine(File);

		++ContainerIt;
	}

	return true;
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

	const int32 nProperties = rStream.ReadLE<int32>();
	const int32 nContainers = rStream.ReadLE<int32>();

	for (int i = 0; i < nProperties; i++)
	{
		const uint32 Key = rStream.ReadLE<int32>();

		FProperty* pProperty = &rProperties.GetProperty(Key);
		WriteBinaryProperty(rStream, pProperty);
	}

	for (int i = 0; i < nContainers; i++)
	{
		const uint32 Key = rStream.ReadLE<int32>();

		FPropertyTreeHashKey *pProp = &rProperties.GetContainer(Key);
		ReadBinary(rStream, *pProp);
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

	FPropertyTreeHashKey::LConstPropertyIterator PropertyIt;
	FPropertyTreeHashKey::LConstContainerIterator ContainerIt;

	rStream.Write<int32>(Properties.GetNumProperties());
	rStream.Write<int32>(Properties.GetNumContainers());

	for (PropertyIt = Properties.GetPropertyIterator(); PropertyIt; ++PropertyIt)
	{
		rStream.WriteLE<uint32>(PropertyIt.GetKey());
		WriteBinaryProperty(rStream, *PropertyIt);
	}

	for (ContainerIt = Properties.GetContainerIterator(); ContainerIt; ++ContainerIt)
	{
		rStream.WriteLE<uint32>(ContainerIt.GetKey());
		WriteBinary(rStream, **ContainerIt);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		WriteBinaryProperty
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteBinaryProperty(FInputStream& rStream, FProperty* pProperty)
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

// ----------------------------------------------------------------
// Name:		WriteBinaryProperty
// Description: N/A
// ----------------------------------------------------------------
void FPropertyUtil::WriteBinaryProperty(FOutputStream& rStream, const FProperty* pProperty)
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
			int Len = FStringTools::Length(pProperty->m_Value_pString);
			rStream.WriteLE<int32>(Len);
			rStream.Write(pProperty->m_Value_pString, Len);
			break;
		}
		default:
			F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Function:	ConvertStringToHashKey
// Description: N/A
// ----------------------------------------------------------------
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

// ----------------------------------------------------------------
// Name:		ConvertHashToStringKey
// Description: N/A
// ----------------------------------------------------------------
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
