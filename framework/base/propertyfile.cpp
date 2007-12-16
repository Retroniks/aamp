// ----------------------------------------------------------------
// File: propertyfile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include <framework/base/sys.h>
#include <framework/base/log.h>
#include <framework/base/file.h>
#include <framework/base/ioutils.h>
#include "propertyfile.h"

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
CPropertyFile::~CPropertyFile()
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
bool CPropertyFile::Read(const CString &Filename)
{
	CFileReader File(Filename.GetPointer());

	return Read(File);
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CPropertyFile::Read(CInputStream &Stream)
{
	// Open
	if (!Stream.IsReady())
		return false;

	TVector<CSMLProperty*> NodeStack;
	CString TokenString;

	int ExpectedTokens = TOKEN_IDENTIFIER;
	int PreviousToken = -1;
	int Token;

    NodeStack.InsertLast(this);

	m_CurrentLine = 1;

	while ((Token = GetToken(Stream, TokenString)) != -1)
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
void CPropertyFile::ReportError(const CString &Msg)
{
	CLog::Write((CString().Format("(%i) : ", m_CurrentLine + 1) + Msg + "\n").GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
int CPropertyFile::GetToken(CInputStream &Reader, CString &rString)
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
			if (Reader.IsEOF())
				return -1;

			NIOUtils::ReadLine(Reader, Line);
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

	Breakpoint();
	return GetProperty(0);
}

// ----------------------------------------------------------------
// Name:		Write
// Description: None
// ----------------------------------------------------------------
bool NFramework::CPropertyFile::Write(COutputStream &rStream, const CStringPropertyContainer &Container)
{
	if (!rStream.IsReady())
		return false;

	// Write variants
	CStringPropertyContainer::CConstVariantIterator VariantIt = Container.GetVariantIterator();

	while (VariantIt.IsValid())
	{
		const CVariant* pVariant = *VariantIt;

		NIOUtils::WriteString(rStream, pVariant->GetTypeAsString());
		NIOUtils::WriteString(rStream, " ");
		NIOUtils::WriteString(rStream, VariantIt.GetKey());
		NIOUtils::WriteString(rStream, " = \"");
		NIOUtils::WriteString(rStream, pVariant->GetValueAsString());
		NIOUtils::WriteString(rStream, "\"");
		NIOUtils::WriteNewLine(rStream);

		++VariantIt;
	}

	// Write containers
	CStringPropertyContainer::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

	while (ContainerIt.IsValid())
	{
		NIOUtils::WriteNewLine(rStream);
		Write(rStream, **ContainerIt);

		++ContainerIt;
	}

	return true;
}
