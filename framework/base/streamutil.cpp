// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "libc.h"
#include "string.h"
#include "stream.h"
#include "streamutil.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NStreamUtil::ReadLine(CInputStream &rStream, CString &rString)
{
	char Char;
	rString.Clear();

	do
	{
		if (rStream.IsEOF())
			return;

		rStream.Read(Char);
	}
	while (Char == 0 || Char == 10 || Char == 13);

	rString += Char;

	while (!rStream.IsEOF())
	{
		rStream.Read(Char);

		if (Char == 10 || Char == 13)
			return;
		else if (Char)
			rString += Char;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NStreamUtil::ReadStream(CInputStream &rStream, CString &rString)
{
	int Size = rStream.GetSize() - rStream.GetPosition();

	rString.SetLength(Size);
	rStream.Read(rString.GetPointer(), Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadStreamAsText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NStreamUtil::ReadStreamAsText(CInputStream &rStream, CString &rString)
{
	CString Line;
	rString.Clear();

	while (!rStream.IsEOF())
	{
		ReadLine(rStream, Line);
		rString += Line;
		rString += '\n';
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NStreamUtil::WriteString(COutputStream &rStream, const char *pString)
{
	rStream.Write(pString, StringLength(pString));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NStreamUtil::WriteString(COutputStream &rStream, const CString &String)
{
	rStream.Write(String.GetPointer(), String.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteNewLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NStreamUtil::WriteNewLine(COutputStream &rStream)
{
	rStream.Write('\n');
}
