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
CConfigSection::CConfigSection(const CString &Name) : m_Name(Name)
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
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CConfigReader::Read(const CString &Filename)
{
	NFoo::CFileReader File(Filename.GetPointer());

	return Read(File);
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CConfigReader::Read(NFoo::CInputStream &Stream)
{
	// Open
	if (!Stream.IsReady())
		return false;

	NFoo::CBlockReader Reader = NFoo::CBlockReader(Stream);

	TVector<CConfigSection*> SectionStack;
	CString TokenString;

	int ExpectedTokens = EToken_Identifier;
	int PreviousToken = -1;

    SectionStack.InsertLast(this);

	m_CurrentLine = 1;

	while (!Reader.EndOfStream())
	{
		int Token = GetToken(Reader, TokenString);

		if (!(ExpectedTokens & Token))
		{
			ReportError(CString().Format("error: unexpected token '%s': expected %d, got %d, previous %d", TokenString.GetPointer(), ExpectedTokens, Token, PreviousToken));
			return false;
		}

		switch (Token)
		{
			case EToken_Identifier:
				ExpectedTokens = EToken_Value | EToken_Begin;

				if (PreviousToken == EToken_Value)
				{
					SectionStack[SectionStack.GetLength() - 2]->m_Sections.InsertLast(SectionStack.GetLast());
					SectionStack.EraseLast();
				}

				SectionStack.InsertLast(new CConfigSection(TokenString));
				break;

			case EToken_Value:
				ExpectedTokens = EToken_Identifier | EToken_Value | EToken_Begin | EToken_End;
				SectionStack.GetLast()->m_Values.InsertLast(TokenString);
				break;

			case EToken_Begin:
				ExpectedTokens = EToken_Identifier | EToken_End;
				break;

			case EToken_End:
				ExpectedTokens = EToken_Identifier | EToken_End;

				if (PreviousToken == EToken_Value)
				{
					SectionStack[SectionStack.GetLength() - 2]->m_Sections.InsertLast(SectionStack.GetLast());
					SectionStack.EraseLast();
				}

				SectionStack[SectionStack.GetLength() - 2]->m_Sections.InsertLast(SectionStack.GetLast());
				SectionStack.EraseLast();
				break;
		}

		PreviousToken = Token;
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		ReportError
// Description: None
// ----------------------------------------------------------------
void CConfigReader::ReportError(const CString &Msg)
{
	CLog::Write((CString().Format("(%i) : ", m_CurrentLine + 1) + Msg + "\n").GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
int CConfigReader::GetToken(NFoo::CInputStream &Reader, CString &rString)
{
	static CString Line;
	static int Index = 0;

	bool IgnoreTokens = false;
	
	rString = "";

	do
	{
		// End comment block
		if (rString.BeginsWith("*/"))
			IgnoreTokens = false;

		// No spaces
		while (Index < Line.GetLength() && (Line[Index] == ' ' || Line[Index] == '\t'))
			Index++;

		// Read a new line?
		while (Index >= Line.GetLength())
		{
			if (Reader.EndOfStream())
				return -1;

			ReadLine(Reader, Line);
			Index = 0;
			m_CurrentLine++;

			// Remove Line Comments
			int CommentPos = Line.Find("//");

			if (CommentPos != -1)
				Line.SetLength(CommentPos);

			while (Index < Line.GetLength() && (Line[Index] == ' ' || Line[Index] == '\t'))
				Index++;
		}

		rString = "";
		Line = Line.ToLower();

		while (Index < Line.GetLength() && Line[Index] != ' ' && Line[Index] != '\t')
			rString += Line[Index++];

		// Begin comment block
		if (rString.BeginsWith("/*"))
			IgnoreTokens = true;
	} while (IgnoreTokens);

	// Identify token type
	if (rString[0] == '"')
	{
		rString.RemoveAll('"');

		return EToken_Value;
	}
	else if (rString[0] == '{')
		return EToken_Begin;
	else if (rString[0] == '}')
		return EToken_End;
	else
		return EToken_Identifier;
}

// ----------------------------------------------------------------
// Name:		FindValue
// Description: None
// ----------------------------------------------------------------
const CString& CConfigSection::FindValue(const CString &Name) const
{
	return FindSection(Name.ToLower()).GetValue(0);
}

// ----------------------------------------------------------------
// Name:		FindSection
// Description: None
// ----------------------------------------------------------------
const CConfigSection& CConfigSection::FindSection(const CString &Name) const
{
	CString n = Name.ToLower();

	for (int i = 0; i < GetNumSections(); i++)
		if (GetSection(i).GetName() == n)
			return GetSection(i);

	throw EException_InvalidArgument;
}
