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
// Name:		CPropertyFile
// Description: None
// ----------------------------------------------------------------
NFramework::CPropertyFile::CPropertyFile()
{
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
void CPropertyFile::ReportError(int CurrentLine, const CString &Msg)
{
	CLog::Write((CString().Format("Line %i : ", CurrentLine + 1) + Msg + "\n").GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetToken
// Description: None
// ----------------------------------------------------------------
CPropertyFile::EToken CPropertyFile::GetToken(CInputStream &rStream, CString &rString, int &rCurrentLine)
{
	static CString Line;
	static int Index = 0;

	bool IgnoreTokens = false;
	bool Quotation = false;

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
			if (rStream.IsEOF())
				return T_EOF;

			NIOUtils::ReadLine(rStream, Line);
			rCurrentLine++;
			Index = 0;

			// Remove Line Comments
			int CommentPos = Line.Find("//");

			if (CommentPos != -1)
				Line.SetLength(CommentPos);

			while (Index < Line.GetLength() && (Line[Index] == ' ' || Line[Index] == '\t'))
				Index++;
		}	

		rString = "";

		while (Index < Line.GetLength() && (Quotation || (Line[Index] != ' ' && Line[Index] != '\t')))
		{
			char Char = Line[Index++];

			if (Char == '"')
				Quotation = !Quotation;

			rString += Char;
		}

		// Begin comment block
		if (rString.BeginsWith("/*"))
			IgnoreTokens = true;
	} while (IgnoreTokens);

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
	if (CVariant::GetTypeFromString(rString) != CVariant::T_UNASSIGNED)
		return T_PROPERTY_TYPE;

	return T_IDENTIFIER;
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CPropertyFile::Read(const CString &Filename)
{
	CBufferedFileReader File(Filename.GetPointer());
	return Read(File);
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
bool CPropertyFile::Read(CInputStream &rStream)
{
	if (!rStream.IsReady())
		return false;

	EToken Token;
	CString TokenString;
	CString PropertyName;
	CVariant::EValueType PropertyType;

	int CurrentLine = 0;
	int ExpectedTokens = T_IDENTIFIER | T_PROPERTY_TYPE;

	CStringPropertyContainer Container;

	while ((Token = GetToken(rStream, TokenString, CurrentLine)) != T_EOF)
	{
		if (!(ExpectedTokens & Token))
		{
			CString Error;
			Error.Format("unexpected token '%s': expected %d, got %d", TokenString.GetPointer(), ExpectedTokens, Token);
			ReportError(CurrentLine, Error);
			return false;
		}

		switch (Token)
		{
			case T_IDENTIFIER:
				ExpectedTokens = T_ASSIGN_OPERATOR | T_BRACKET_BEGIN;
				PropertyName = TokenString;
				break;

			case T_PROPERTY_TYPE:
				ExpectedTokens = T_IDENTIFIER;
				PropertyType = CVariant::GetTypeFromString(TokenString);
				if (PropertyType == CVariant::T_UNASSIGNED)
				{
					CString Error;
					Error.Format("unknown type '%s' used", TokenString.GetPointer());
					ReportError(CurrentLine, Error);
					return false;
				}
				break;

			case T_PROPERTY_VALUE:
			{
				ExpectedTokens = T_IDENTIFIER | T_PROPERTY_TYPE | T_BRACKET_END;

				CVariant *pVariant = new CVariant;
				pVariant->SetValue(PropertyType, TokenString);
				Container.SetVariant(PropertyName, pVariant);
				break;
			}

			case T_BRACKET_BEGIN:
				ExpectedTokens = T_IDENTIFIER | T_PROPERTY_TYPE | T_BRACKET_END;
				break;

			case T_BRACKET_END:
				ExpectedTokens = T_IDENTIFIER | T_PROPERTY_TYPE | T_BRACKET_END;
				break;

			case T_ASSIGN_OPERATOR:
				ExpectedTokens = T_PROPERTY_VALUE;
				break;
		}
	}

	return true;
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
