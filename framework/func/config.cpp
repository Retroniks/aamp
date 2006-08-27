// ----------------------------------------------------------------
// File: config.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/base.h>
#include <framework/base/log.h>
#include <framework/func/stringio.h>
#include "config.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConfigNode::CConfigNode(const CString &Name) : m_Name(Name)
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConfigNode::~CConfigNode()
{
	m_Nodes.DeleteAndClear();
}


// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CConfig::~CConfig()
{
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CConfig::Read(const CString &Filename)
{
	NFoo::CFileReader File(Filename.GetPointer());

	return Read(File);
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CConfig::Read(NFoo::CInputStream &Stream)
{
	// Open
	if (!Stream.IsReady())
		return false;

	NFoo::CBlockReader Reader = NFoo::CBlockReader(Stream);

	TVector<CConfigNode*> NodeStack;
	CString TokenString;

	int ExpectedTokens = EToken_Identifier;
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
			case EToken_Identifier:
			{
				if (PreviousToken == EToken_String)
					NodeStack.EraseLast();

				ExpectedTokens = EToken_String | EToken_Begin;
				CConfigNode *pNode = new CConfigNode(TokenString);

				NodeStack.GetLast()->m_Nodes.InsertLast(pNode);
				NodeStack.InsertLast(pNode);
				break;
			}

			case EToken_String:
				ExpectedTokens = EToken_Identifier | EToken_String | EToken_Begin | EToken_End;
				NodeStack.GetLast()->m_Values.InsertLast(TokenString);
				break;

			case EToken_Begin:
				ExpectedTokens = EToken_Identifier | EToken_End;
				break;

			case EToken_End:
				if (PreviousToken == EToken_String)
					NodeStack.EraseLast();

				ExpectedTokens = EToken_Identifier | EToken_End;
				NodeStack.EraseLast();
				break;
		}

		PreviousToken = Token;
	}

	if (PreviousToken == EToken_String)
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
void CConfig::ReportError(const CString &Msg)
{
	CLog::Write((CString().Format("(%i) : ", m_CurrentLine + 1) + Msg + "\n").GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
int CConfig::GetToken(NFoo::CInputStream &Reader, CString &rString)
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

		return EToken_String;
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
const CString& CConfigNode::FindValue(const CString &Name) const
{
	return FindSubNode(Name.GetLowerCase()).GetValue(0);
}

// ----------------------------------------------------------------
// Name:		FindSubNode
// Description: None
// ----------------------------------------------------------------
const CConfigNode& CConfigNode::FindSubNode(const CString &Name) const
{
	CString n = Name.GetLowerCase();

	for (int i = 0; i < GetNumSubNodes(); i++)
		if (GetSubNode(i).GetName() == n)
			return GetSubNode(i);

	throw EException_InvalidArgument;
}
