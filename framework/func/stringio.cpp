// ----------------------------------------------------------------
// File: stringio.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "stringio.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		ReadTextFile
// Description: None
// ----------------------------------------------------------------
void NFramework::ReadTextFile(NFoo::CInputStream &rFile, CString &rString)
{
	CString Line;

	rString.Clear();

	while (!rFile.EndOfStream())
	{
		ReadLine(rFile, Line);
		rString += Line + '\n';
	}
}

// ----------------------------------------------------------------
// Name:		ReadLine
// Description: None
// ----------------------------------------------------------------
void NFramework::ReadLine(NFoo::CInputStream &rFile, CString &rString)
{
	int8 Char;
	rString.Clear();

	do
	{
		if (rFile.EndOfStream())
			return;

		rFile.ReadNE(Char);
	}
	while (Char == 0 || Char == 10 || Char == 13);

	rString += Char;

	while (!rFile.EndOfStream())
	{
		rFile.ReadNE(Char);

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
void NFramework::WriteLine(NFoo::COutputStream &rFile, const CString &String)
{
	rFile.Write(String.CStr(), String.Length());
}
