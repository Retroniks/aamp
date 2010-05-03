// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "libc.h"
#include "string.h"
#include "stream.h"
#include "streamutil.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::ReadLine(FInputStream &rStream, FString &rString)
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
void FStreamUtil::ReadStream(FInputStream &rStream, FString &rString)
{
	int Size = rStream.GetSize() - rStream.GetPosition();

	rString.SetLength(Size);
	rStream.Read(rString.GetPtr(), Size);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadStreamAsText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::ReadStreamAsText(FInputStream &rStream, FString &rString)
{
	FString Line;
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
void FStreamUtil::WriteLine(FOutputStream &rStream, const FString &String)
{
	WriteString(rStream, String);
	WriteNewLine(rStream);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::WriteString(FOutputStream &rStream, const char *pString)
{
	rStream.Write(pString, FCStringLength(pString));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::WriteString(FOutputStream &rStream, const FString &String)
{
	rStream.Write(String.GetPtr(), String.GetLength());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteNewLine
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::WriteNewLine(FOutputStream &rStream)
{
	rStream.Write('\n');													   
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteStringBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::WriteStringBinary(FOutputStream &rStream, const char *pString)
{
	int16 Len = FCStringLength(pString);

	rStream.WriteLE(Len);
	rStream.Write(pString, Len);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteStringBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::WriteStringBinary(FOutputStream &rStream, const FString &String)
{
	int16 Len = String.GetLength();

	rStream.WriteLE(Len);
	rStream.Write(String.GetPtr(), Len);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadStringBinary
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStreamUtil::ReadStringBinary(FInputStream &rStream, FString &rString)
{
	int16 Len = rStream.ReadLE<int16>();

	rString.SetLength(Len);
	rStream.Read(rString.GetPtr(), Len);
}