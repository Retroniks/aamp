// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertyfile.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/base.h>
#include <framework/base/system.h>
#include <framework/base/file.h>
#include "propertyfile.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CPropertyUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CPropertyUtil::CPropertyUtil()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CPropertyUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CPropertyUtil::~CPropertyUtil()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReportError
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CPropertyUtil::ReportError(const CString &Msg, int LineNumber)
{
	CString ErrorString;
	
	ErrorString.Format("%s(%i) : error : %s\n", m_pStream->GetDebugName().GetPtr(), LineNumber + 1, Msg.GetPtr());

	F_TRACE(ErrorString.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteNewLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CPropertyUtil::WriteNewLine(COutputStream &rStream, int Indentation)
{
	NStreamUtil::WriteNewLine(rStream);

	for (int i = 0; i < Indentation; i++)
		NStreamUtil::WriteString(rStream, "\t");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CPropertyUtil::LoadBinary(CInputStream &rStream, CPropertyContainer &rProp)
{
	rProp.Clear();

	int32 nVariants;
	int32 nContainers;

	rStream.ReadLE<int32>(nVariants);
	rStream.ReadLE<int32>(nContainers);

	for (int i = 0; i < nVariants; i++)
	{
		int32 Key = rStream.ReadLE<int32>();

		CVariant *pVariant = new CVariant;
		Binary_ReadVariant(rStream, pVariant);

		rProp.SetVariant(Key, pVariant);
	}

	for (int i = 0; i < nContainers; i++)
	{
		int32 Key = rStream.ReadLE<int32>();

		CPropertyContainer *pProp = new CPropertyContainer;
		LoadBinary(rStream, *pProp);

		rProp.SetContainer(Key, pProp);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SaveBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CPropertyUtil::SaveBinary(COutputStream &rStream, const CPropertyContainer &Prop)
{
	CPropertyContainer::CConstVariantIterator VariantIt;
	CPropertyContainer::CConstContainerIterator ContainerIt;

	rStream.Write<int32>(Prop.GetNumVariants());
	rStream.Write<int32>(Prop.GetNumContainers());

	for (VariantIt = Prop.GetVariantIterator(); VariantIt.IsValid(); ++VariantIt)
	{
		rStream.WriteLE<int32>(VariantIt.GetKey());
		Binary_WriteVariant(rStream, *VariantIt);
	}

	for (ContainerIt = Prop.GetContainerIterator(); ContainerIt.IsValid(); ++ContainerIt)
	{
		rStream.WriteLE<int32>(ContainerIt.GetKey());
		SaveBinary(rStream, **ContainerIt);
	}
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Binary_ReadVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CPropertyUtil::Binary_ReadVariant(CInputStream &rStream, CVariant *pVariant)
{
	pVariant->m_Type = (CVariant::EType)rStream.ReadLE<int32>();

	switch (pVariant->m_Type)
	{
	case CVariant::T_BOOL:
		pVariant->m_Value_Bool = rStream.ReadLE<int8>() != 0;
		break;
	case CVariant::T_INT32:
		pVariant->m_Value_Int = rStream.ReadLE<int32>();
		break;
	case CVariant::T_FLOAT32:
		rStream.ReadLE<fp32>(pVariant->m_Value_Float);
		break;
	case CVariant::T_VEC2:
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec2[0]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec2[1]);
		break;
	case CVariant::T_VEC3:
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec3[0]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec3[1]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec3[2]);
		break;
	case CVariant::T_VEC4:
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec4[0]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec4[1]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec4[2]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Vec4[3]);
		break;
	case CVariant::T_MAT4:
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[0]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[1]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[2]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[3]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[4]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[5]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[6]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[7]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[8]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[9]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[10]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[11]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[12]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[13]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[14]);
		rStream.ReadLE<fp32>(pVariant->m_Value_Mat4[15]);
		break;
	case CVariant::T_STRING:
		{
			CString String;
			String.SetLength(rStream.ReadLE<int32>());
			rStream.Read(String.GetPtr(), String.GetLength());
			pVariant->SetValue(String);
			break;
		}
	default:
		F_BREAKPOINT();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Binary_WriteVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CPropertyUtil::Binary_WriteVariant(COutputStream &rStream, const CVariant *pVariant)
{
	CVariant::EType Type = pVariant->GetType();

	rStream.WriteLE<int32>(Type);

	switch (Type)
	{
		case CVariant::T_BOOL:
			rStream.WriteLE<int8>(pVariant->m_Value_Bool);
			break;
		case CVariant::T_INT32:
			rStream.WriteLE<int32>(pVariant->m_Value_Int);
			break;
		case CVariant::T_FLOAT32:
			rStream.WriteLE<fp32>(pVariant->m_Value_Float);
			break;
		case CVariant::T_VEC2:
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec2[0]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec2[1]);
			break;
		case CVariant::T_VEC3:
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec3[0]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec3[1]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec3[2]);
			break;
		case CVariant::T_VEC4:
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec4[0]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec4[1]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec4[2]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Vec4[3]);
			break;
		case CVariant::T_MAT4:
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[0]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[1]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[2]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[3]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[4]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[5]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[6]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[7]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[8]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[9]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[10]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[11]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[12]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[13]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[14]);
			rStream.WriteLE<fp32>(pVariant->m_Value_Mat4[15]);
			break;
		case CVariant::T_STRING:
		{
			int Len = StringLength(pVariant->m_Value_pString);
			rStream.WriteLE<int32>(Len);
			rStream.Write(pVariant->m_Value_pString, Len);
			break;
		}
		default:
			F_BREAKPOINT();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Text_ParseNext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CPropertyUtil::EToken CPropertyUtil::Text_ParseNext(CInputStream &rStream, CString &rString, int &rLineNumber)
{
	static CString Line;
	static int Index = 0;

	bool bQuotation = false;
	bool bIgnoreTokens = false;

	rString.Clear();

	const CString &CommendStart = "/*";
	const CString &CommendEnd	= "*/";
	const CString &LineComment	= "//";

	do
	{
		// End comment block
		if (rString.BeginsWith(CommendEnd))
			bIgnoreTokens = false;

		// No spaces
		while (Index < Line.GetLength() && (Line[Index] == ' ' || Line[Index] == '\t'))
			Index++;

		// Read a new line?
		while (Index >= Line.GetLength())
		{
			if (rStream.IsEOF())
				return T_EOF;

			NStreamUtil::ReadLine(rStream, Line);

			rLineNumber++;
			Index = 0;

			// Remove Line Comments
			int CommentPos = Line.Find(LineComment);

			if (CommentPos != -1)
				Line.SetLength(CommentPos);

			while (Index < Line.GetLength() && (Line[Index] == ' ' || Line[Index] == '\t'))
				Index++;
		}	

		rString.Clear();

		while (Index < Line.GetLength() && (bQuotation || (Line[Index] != ' ' && Line[Index] != '\t')))
		{
			char Char = Line[Index++];

			if (Char == '"')
				bQuotation = !bQuotation;

			rString += Char;
		}

		// Begin comment block
		if (rString.BeginsWith(CommendStart))
			bIgnoreTokens = true;
	}
	while (bIgnoreTokens);

	// Identify token type
	if (rString[0] == '{')
		return T_BRACKET_BEGIN;
	if (rString[0] == '}')
		return T_BRACKET_END;
	if (rString[0] == '=')
		return T_ASSIGN_OPERATOR;
	if (rString[0] == '"')
	{
		rString.RemoveAll('"');
		return T_PROPERTY_VALUE;
	}
	if (rString == "container")
		return T_CONTAINER;
	if (rString == "join")
		return T_JOIN;
	if (rString == "join_file")
		return T_JOIN_FILE;
	if (CVariant::GetTypeFromString(rString) != CVariant::T_UNASSIGNED)
		return T_PROPERTY_TYPE;

	return T_IDENTIFIER;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConvertStringToHashKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CPropertyUtil::ConvertStringToHashKey(const CStringPropertyContainer &In, CPropertyContainer &rOut)
{
	rOut.Clear();

	CStringPropertyContainer::CConstVariantIterator VariantIt = In.GetVariantIterator();
	while (VariantIt.IsValid())
	{
		rOut.SetVariant(VariantIt.GetKey(), new CVariant(**VariantIt));
		++VariantIt;
	}

	CStringPropertyContainer::CConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt.IsValid())
	{
		CPropertyContainer *pPC = new CPropertyContainer;
		rOut.SetContainer(ContainerIt.GetKey(), pPC);

		ConvertStringToHashKey(**ContainerIt, *pPC);

		++ContainerIt;
	}
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ConvertHashToStringKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CPropertyUtil::ConvertHashToStringKey(const CPropertyContainer &In, CStringPropertyContainer &rOut)
{
	rOut.Clear();

	CString Key;

	CPropertyContainer::CConstVariantIterator VariantIt = In.GetVariantIterator();
	while (VariantIt.IsValid())
	{
		Key.Format("%x", VariantIt.GetKey());

		rOut.SetVariant(Key, new CVariant(**VariantIt));
		++VariantIt;
	}

	CPropertyContainer::CConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt.IsValid())
	{
		Key.Format("%x", ContainerIt.GetKey());

		CStringPropertyContainer *pPC = new CStringPropertyContainer;
		rOut.SetContainer(Key, pPC);

		ConvertHashToStringKey(**ContainerIt, *pPC);

		++ContainerIt;
	}
}
