// ----------------------------------------------------------------
// File: smlfile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/base.h>
#include <framework/base/log.h>
#include <framework/func/stringio.h>
#include "smlfile.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSMLProperty::CSMLProperty(const CString &Name) : m_Name(Name)
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSMLProperty::~CSMLProperty()
{
	m_Properties.DeleteAndClear();
}


// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSMLFile::~CSMLFile()
{
}

// ----------------------------------------------------------------
// Name:		Equals
// Description: None
// ----------------------------------------------------------------
bool CSMLProperty::Equals(const char *pName, int Args) const
{
	return GetName() == pName && GetNumValues() == Args;
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CSMLFile::Read(const CString &Filename)
{
	NFoo::CFileReader File(Filename.GetPointer());

	return Read(File);
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CSMLFile::Read(NFoo::CInputStream &Stream)
{
	// Open
	if (!Stream.IsReady())
		return false;

	NFoo::CBlockReader Reader = NFoo::CBlockReader(Stream);

	TVector<CSMLProperty*> NodeStack;
	CString TokenString;

	int ExpectedTokens = TOKEN_IDENTIFIER;
	int PreviousToken = -1;
	int Token;

    NodeStack.InsertLast(this);

	m_CurrentLine = 1;

	while ((Token = GetToken(Reader, TokenString)) != -1)
	{
		if (!(ExpectedTokens & Token))
		{
			ReportError(CString().Format("error: unexpected token '%s': expected %d, got %d, previous %d", TokenString.GetPointer(), ExpectedTokens, Token, PreviousToken));
			return false;
		}

		switch (Token)
		{
			case TOKEN_IDENTIFIER:
			{
				if (PreviousToken == TOKEN_STRING)
					NodeStack.EraseLast();

				ExpectedTokens = TOKEN_STRING | TOKEN_BEGIN;
				CSMLProperty *pNode = new CSMLProperty(TokenString);

				NodeStack.GetLast()->m_Properties.InsertLast(pNode);
				NodeStack.InsertLast(pNode);
				break;
			}

			case TOKEN_STRING:
				ExpectedTokens = TOKEN_IDENTIFIER | TOKEN_STRING | TOKEN_BEGIN | TOKEN_END;
				NodeStack.GetLast()->m_Values.InsertLast(TokenString);
				break;

			case TOKEN_BEGIN:
				ExpectedTokens = TOKEN_IDENTIFIER | TOKEN_END;
				break;

			case TOKEN_END:
				if (PreviousToken == TOKEN_STRING)
					NodeStack.EraseLast();

				ExpectedTokens = TOKEN_IDENTIFIER | TOKEN_END;
				NodeStack.EraseLast();
				break;
		}

		PreviousToken = Token;
	}

	if (PreviousToken == TOKEN_STRING)
		NodeStack.EraseLast();

	if (NodeStack.GetLength() > 1)
	{
		ReportError("unexpected end of file");
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		ReportError
// Description: None
// ----------------------------------------------------------------
void CSMLFile::ReportError(const CString &Msg)
{
	CLog::Write((CString().Format("(%i) : ", m_CurrentLine + 1) + Msg + "\n").GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
int CSMLFile::GetToken(NFoo::CInputStream &Reader, CString &rString)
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
			m_CurrentLine++;
			Index = 0;

			// Remove Line Comments
			int CommentPos = Line.Find("//");

			if (CommentPos != -1)
				Line.SetLength(CommentPos);

			while (Index < Line.GetLength() && (Line[Index] == ' ' || Line[Index] == '\t'))
				Index++;
		}

		rString = "";
		Line = Line.GetLowerCase();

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

		return TOKEN_STRING;
	}
	else if (rString[0] == '{')
		return TOKEN_BEGIN;
	else if (rString[0] == '}')
		return TOKEN_END;
	else
		return TOKEN_IDENTIFIER;
}

// ----------------------------------------------------------------
// Name:		FindValue
// Description: None
// ----------------------------------------------------------------
const CString& CSMLProperty::FindValue(const CString &Name) const
{
	return FindProperty(Name.GetLowerCase()).GetValue(0);
}

// ----------------------------------------------------------------
// Name:		FindSubNode
// Description: None
// ----------------------------------------------------------------
const CSMLProperty& CSMLProperty::FindProperty(const CString &Name) const
{
	CString n = Name.GetLowerCase();

	for (int i = 0; i < GetNumProperties(); i++)
		if (GetProperty(i).GetName() == n)
			return GetProperty(i);

	NFoo::DebugBreak();
	return GetProperty(0);
}
