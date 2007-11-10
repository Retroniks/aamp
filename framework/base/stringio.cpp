// ----------------------------------------------------------------
// File: stringio.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "string.h"
#include "stream.h"
#include "stringio.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		ReadFile
// Description: None
// ----------------------------------------------------------------
void NFramework::ReadFile(CInputStream &rStream, CString &rString)
{
	int Size = rStream.GetSize() - rStream.GetPosition();

	rString.SetLength(Size);
	rStream.Read(rString.GetPointer(), Size);
}

// ----------------------------------------------------------------
// Name:		ReadTextFile
// Description: None
// ----------------------------------------------------------------
void NFramework::ReadTextFile(CInputStream &rStream, CString &rString)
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

// ----------------------------------------------------------------
// Name:		ReadLine
// Description: None
// ----------------------------------------------------------------
void NFramework::ReadLine(CInputStream &rStream, CString &rString)
{
	char Char;

	do
	{
		if (rStream.IsEOF())
			return;

		rStream.Read(Char);
	}
	while (Char == 0 || Char == 10 || Char == 13);

	rString.Clear();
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

// ----------------------------------------------------------------
// Name:		WriteLine
// Description: None
// ----------------------------------------------------------------
void NFramework::WriteLine(COutputStream &rStream, const CString &String)
{
	rStream.Write(String.GetPointer(), String.GetLength());
}
