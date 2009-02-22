// ----------------------------------------------------------------
// File: propertyfile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/system.h>
#include <framework/base/log.h>
#include <framework/base/file.h>
#include "propertyfile.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		CPropertyFile
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyFile::CPropertyFile()
{
	m_CurrentLine = 0;
	m_CurrentIndentation = 0;
	m_GeneratedKey = 0;
}

// ----------------------------------------------------------------
// Name:		~CPropertyFile
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyFile::~CPropertyFile()
{
}

// ----------------------------------------------------------------
// Name:		ReportError
// Description: None
// ----------------------------------------------------------------
void CPropertyFile::ReportError(const CString &Msg)
{
	CString ErrorString;
	
	ErrorString.Format("%s(%i) : error : %s\n", m_pStream->GetDebugName().GetPointer(), m_CurrentLine + 1, Msg.GetPointer());

	CLog::Write(ErrorString);
}

// ----------------------------------------------------------------
// Name:		WriteNewLine
// Description: None
// ----------------------------------------------------------------
void NFramework::CPropertyFile::WriteNewLine(COutputStream &rStream)
{
	NStreamUtil::WriteNewLine(rStream);

	for (int i = 0; i < m_CurrentIndentation; i++)
		NStreamUtil::WriteString(rStream, "\t");
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
CPropertyFile::EToken CPropertyFile::GetToken(CInputStream &rStream, CString &rString)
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

			m_CurrentLine++;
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
