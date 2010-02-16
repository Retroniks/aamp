// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: registryutil.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/base.h>
#include <framework/base/system.h>
#include <framework/base/file.h>
#include "registryutil.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseNext
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CRegistryUtil::CScanner::ParseNext(CInputStream &rStream)
{
	bool bQuotation = false;
	bool bIgnoreTokens = false;

	m_OutputPrev = m_Output;
	m_Output.Clear();

	const CString &CommendStart = "/*";
	const CString &CommendEnd	= "*/";
	const CString &LineComment	= "//";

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

			CStreamUtil::ReadLine(rStream, m_Line);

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
bool CRegistryUtil::CScanner::ParseNextLine(CInputStream &rStream)
{
	m_OutputPrev = m_Output;
	m_Output = m_Line.GetSubString(m_iChar);
	m_Line.Clear();
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IdentifyToken
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CRegistryUtil::EToken CRegistryUtil::CScanner::IdentifyToken(bool bIniFile) const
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
	if (m_Output == "container")
		return T_CONTAINER;
	if (m_Output == "join")
		return T_JOIN;
	if (m_Output == "join_file")
		return T_JOIN_FILE;
	if (CVariant::GetTypeFromString(m_Output) != CVariant::T_UNASSIGNED)
		return T_PROPERTY_TYPE;

	return T_IDENTIFIER;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CRegistryUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRegistryUtil::CRegistryUtil()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CRegistryUtil
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CRegistryUtil::~CRegistryUtil()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadText_ReportError
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRegistryUtil::LoadText_ReportError(CInputStream &rStream, const CString &Msg, int LineNumber)
{
	CString ErrorString;	
	ErrorString.Format("%s(%i) : error : %s\n", rStream.GetDebugName().GetPtr(), LineNumber + 1, Msg.GetPtr());

	Sys_TraceMsg(ErrorString.GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SaveText_NewLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRegistryUtil::SaveText_NewLine(COutputStream &rStream, int Indentation)
{
	CStreamUtil::WriteNewLine(rStream);

	for (int i = 0; i < Indentation; i++)
		CStreamUtil::WriteString(rStream, "\t");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadINI
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRegistryUtil::LoadINI(CInputStream &rStream, CRegistryStr &rReg)
{
	if (!rStream.IsReady())
		return false;

	rReg.Clear();

	CScanner Scanner;
	CRegistryStr *pSection = 0x0;

	EToken Token = T_UNASSIGNED;
	EToken LastToken = T_UNASSIGNED;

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
					CString SectionName = Scanner.GetOutput();
					SectionName.RemoveAll('[');
					SectionName.RemoveAll(']');

					pSection = &rReg.GetContainer(SectionName);
					ExpectedTokens = T_IDENTIFIER;
				}
				break;
			}
			
			case T_ASSIGN_OPERATOR:
			{
				CVariant *pVariant = &pSection->GetVariant(Scanner.GetOutputPrev());
				Scanner.ParseNextLine(rStream);
				pVariant->SetValue(Scanner.GetOutput());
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
bool NFramework::CRegistryUtil::SaveINI(COutputStream &rStream, const CRegistryStr &Reg)
{
	if (!rStream.IsReady())
		return false;

	CString Value;

	CRegistryStr::CConstContainerIterator ContainerIt = Reg.GetContainerIterator();
	while (ContainerIt.IsValid())
	{
		CStreamUtil::WriteLine(rStream, "[" + ContainerIt.GetKey() + "]");
		
		CRegistryStr::CVariantIterator VariantIt = (*ContainerIt)->GetVariantIterator();
		while (VariantIt.IsValid())
		{
			bool bValueOK = (*VariantIt)->GetValueAsString(Value);
			F_ASSERT(bValueOK);

			CStreamUtil::WriteString(rStream, VariantIt.GetKey());
			CStreamUtil::WriteString(rStream, "=");
			CStreamUtil::WriteString(rStream, Value);
			CStreamUtil::WriteNewLine(rStream);

			++VariantIt;
		}

		CStreamUtil::WriteNewLine(rStream);

		++ContainerIt;
	}
		
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRegistryUtil::LoadBinary(CInputStream &rStream, CRegistry &rReg)
{
	if (!rStream.IsReady())
		return false;

	rReg.Clear();

	int32 nVariants = rStream.ReadLE<int32>();
	int32 nContainers = rStream.ReadLE<int32>();

	for (int i = 0; i < nVariants; i++)
	{
		int32 Key = rStream.ReadLE<int32>();

		CVariant *pVariant = &rReg.GetVariant(Key);
		LoadBinaryVariant(rStream, pVariant);
	}

	for (int i = 0; i < nContainers; i++)
	{
		int32 Key = rStream.ReadLE<int32>();

		CRegistry *pProp = &rReg.GetContainer(Key);
		LoadBinary(rStream, *pProp);
	}
	
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SaveBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CRegistryUtil::SaveBinary(COutputStream &rStream, const CRegistry &Reg)
{
	if (!rStream.IsReady())
		return false;

	CRegistry::CConstVariantIterator VariantIt;
	CRegistry::CConstContainerIterator ContainerIt;

	rStream.Write<int32>(Reg.GetNumVariants());
	rStream.Write<int32>(Reg.GetNumContainers());

	for (VariantIt = Reg.GetVariantIterator(); VariantIt; ++VariantIt)
	{
		rStream.WriteLE<int32>(VariantIt.GetKey());
		SaveBinaryVariant(rStream, *VariantIt);
	}

	for (ContainerIt = Reg.GetContainerIterator(); ContainerIt; ++ContainerIt)
	{
		rStream.WriteLE<int32>(ContainerIt.GetKey());
		SaveBinary(rStream, **ContainerIt);
	}
	
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		LoadBinaryVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRegistryUtil::LoadBinaryVariant(CInputStream &rStream, CVariant *pVariant)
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
		F_BREAKPOINT;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		SaveBinaryVariant
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRegistryUtil::SaveBinaryVariant(COutputStream &rStream, const CVariant *pVariant)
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
			F_BREAKPOINT;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConvertStringToHashKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CRegistryUtil::ConvertStringToHashKey(const CRegistryStr &In, CRegistry &rOut)
{
	rOut.Clear();

	CRegistryStr::CConstVariantIterator VariantIt = In.GetVariantIterator();
	while (VariantIt)
	{
		rOut.SetVariant(VariantIt.GetKey(), FNew CVariant(**VariantIt));
		++VariantIt;
	}

	CRegistryStr::CConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt)
	{
		CRegistry *pPC = FNew CRegistry;
		rOut.SetContainer(ContainerIt.GetKey(), pPC);

		ConvertStringToHashKey(**ContainerIt, *pPC);

		++ContainerIt;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		ConvertHashToStringKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CRegistryUtil::ConvertHashToStringKey(const CRegistry &In, CRegistryStr &rOut)
{
	rOut.Clear();

	CString Key;

	CRegistry::CConstVariantIterator VariantIt = In.GetVariantIterator();
	while (VariantIt)
	{
		Key.Format("%x", (int)VariantIt.GetKey());

		rOut.SetVariant(Key, FNew CVariant(**VariantIt));
		++VariantIt;
	}

	CRegistry::CConstContainerIterator ContainerIt = In.GetContainerIterator();
	while (ContainerIt)
	{
		Key.Format("%x", (int)ContainerIt.GetKey());

		CRegistryStr *pPC = FNew CRegistryStr;
		rOut.SetContainer(Key, pPC);

		ConvertHashToStringKey(**ContainerIt, *pPC);

		++ContainerIt;
	}
}
