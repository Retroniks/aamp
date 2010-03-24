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
void NFramework::CStreamUtil::ReadLine(CInputStream &rStream, CString &rString)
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
void NFramework::CStreamUtil::ReadStream(CInputStream &rStream, CString &rString)
{
	int Size = rStream.GetSize() - rStream.GetPosition();

	rString.SetLength(Size);
	rStream.Read(rString.GetPtr(), Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadStreamAsText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::ReadStreamAsText(CInputStream &rStream, CString &rString)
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
// Function:	WriteLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::WriteLine(COutputStream &rStream, const CString &String)
{
	WriteString(rStream, String);
	WriteNewLine(rStream);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::WriteString(COutputStream &rStream, const char *pString)
{
	rStream.Write(pString, FStringLength(pString));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::WriteString(COutputStream &rStream, const CString &String)
{
	rStream.Write(String.GetPtr(), String.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteNewLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::WriteNewLine(COutputStream &rStream)
{
	rStream.Write('\n');													   
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteStringBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::WriteStringBinary(COutputStream &rStream, const char *pString)
{
	int16 Len = FStringLength(pString);

	rStream.WriteLE(Len);
	rStream.Write(pString, Len);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteStringBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::WriteStringBinary(COutputStream &rStream, const CString &String)
{
	int16 Len = String.GetLength();

	rStream.WriteLE(Len);
	rStream.Write(String.GetPtr(), Len);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadStringBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CStreamUtil::ReadStringBinary(CInputStream &rStream, CString &rString)
{
	int16 Len = rStream.ReadLE<int16>();

	rString.SetLength(Len);
	rStream.Read(rString.GetPtr(), Len);
}