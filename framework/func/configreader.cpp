// ----------------------------------------------------------------
// File: configreader.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cctype>
#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/base.h>
#include <framework/base/log.h>
#include <framework/func/stringio.h>
#include "configreader.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConfigSection::CConfigSection(const CString &_Name) : m_Name(_Name)
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConfigSection::~CConfigSection()
{
	m_Sections.DeleteAndClear();
}


// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConfigReader::~CConfigReader()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CConfigReader::Clear()
{
}

// ----------------------------------------------------------------
// Name:		Parse
// Description: None
// ----------------------------------------------------------------
bool CConfigReader::Parse(const CString &_Filename)
{
	// Open
	if (!m_File.Open(_Filename.CStr()))
		return false;

	m_Filename = _Filename;
	m_CurrentLine = 1;

	TVector<CConfigSection*> SectionStack;
	CString TokenString;

	int ExpectedTokens = EToken_Identifier;
	int PreviousToken = -1;

	SectionStack.InsertLast(this);

	while (!m_File.EndOfStream())
	{
		TokenString = "nasse";
		int Token = GetToken(TokenString);

		if (!(ExpectedTokens & Token))
		{
			ReportError(CString().Format("error: unexpected token '%s': expected %d, got %d, previous %d", TokenString.CStr(), ExpectedTokens, Token, PreviousToken));
			return false;
		}

		switch (Token)
		{
			case EToken_Identifier:
				ExpectedTokens = EToken_Value | EToken_Begin;

				if (PreviousToken == EToken_Value)
				{
					SectionStack[SectionStack.Length() - 2]->m_Sections.InsertLast(SectionStack.Last());
					SectionStack.EraseLast();
				}

				SectionStack.InsertLast(new CConfigSection(TokenString));
				break;

			case EToken_Value:
				ExpectedTokens = EToken_Identifier | EToken_Value | EToken_Begin | EToken_End;
				
				SectionStack.Last()->m_Values.InsertLast(TokenString);
				break;

			case EToken_Begin:
				ExpectedTokens = EToken_Identifier | EToken_End;
				break;

			case EToken_End:
				ExpectedTokens = EToken_Identifier | EToken_End;

				if (PreviousToken == EToken_Value)
				{
					SectionStack[SectionStack.Length() - 2]->m_Sections.InsertLast(SectionStack.Last());
					SectionStack.EraseLast();
				}

				SectionStack[SectionStack.Length() - 2]->m_Sections.InsertLast(SectionStack.Last());
				SectionStack.EraseLast();
				break;
		}

		PreviousToken = Token;
	}

	m_File.Close();

	return true;
}

// ----------------------------------------------------------------
// Name:		ReportError
// Description: None
// ----------------------------------------------------------------
void CConfigReader::ReportError(const CString &_Msg)
{
	CLog::Write((m_Filename + CString().Format("(%i) : ", m_CurrentLine + 1) + _Msg + "\n").CStr());
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
int CConfigReader::GetToken(CString &_rString)
{
	static CString Line;
	static int Index = 0;

	bool IgnoreTokens = false;
	
	_rString = "";

	do
	{
		// End comment block
		if (_rString.BeginsWith("*/"))
			IgnoreTokens = false;

		// No spaces
		while (Index < Line.Length() && (Line[Index] == ' ' || Line[Index] == '\t'))
			Index++;

		// Read a new line?
		while (Index >= Line.Length())
		{
			if (m_File.EndOfStream())
				return -1;

			ReadLine(m_File, Line);
			Index = 0;
			m_CurrentLine++;

			// Remove Line Comments
			int CommentPos = Line.Find("//");

			if (CommentPos != -1)
				Line.SetLength(CommentPos);

			while (Index < Line.Length() && (Line[Index] == ' ' || Line[Index] == '\t'))
				Index++;
		}

		_rString = "";
		Line = Line.ToLower();

		while (Index < Line.Length() && Line[Index] != ' ' && Line[Index] != '\t')
			_rString += Line[Index++];

		// Begin comment block
		if (_rString.BeginsWith("/*"))
			IgnoreTokens = true;
	} while (IgnoreTokens);

	// Identify token type
	if (_rString[0] == '"')
	{
		_rString.RemoveAll('"');

		return EToken_Value;
	}
	else if (_rString[0] == '{')
		return EToken_Begin;
	else if (_rString[0] == '}')
		return EToken_End;
	else
		return EToken_Identifier;
}

// ----------------------------------------------------------------
// Name:		FindValue
// Description: None
// ----------------------------------------------------------------
const CString& CConfigSection::FindValue(const CString &_Name) const
{
	return FindSection(_Name.ToLower()).Value(0);
}

// ----------------------------------------------------------------
// Name:		FindSection
// Description: None
// ----------------------------------------------------------------
const CConfigSection& CConfigSection::FindSection(const CString &_Name) const
{
	CString Name = _Name.ToLower();

	for (int i = 0; i < NumSections(); i++)
		if (Section(i).Name() == Name)
			return Section(i);

	throw EException_InvalidArgument;
}
