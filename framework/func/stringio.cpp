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
void NFramework::ReadTextFile(NFoo::CInputStream &_rFile, CString &_rString)
{
	CString Line;

	_rString.Clear();

	while (!_rFile.EndOfStream())
	{
		ReadLine(_rFile, Line);
		_rString += Line + '\n';
	}
}

// ----------------------------------------------------------------
// Name:		ReadLine
// Description: None
// ----------------------------------------------------------------
void NFramework::ReadLine(NFoo::CInputStream &_rFile, CString &_rString)
{
	int8 Char;
	_rString.Clear();

	do
	{
		if (_rFile.EndOfStream())
			return;

		_rFile.ReadNE(Char);
	}
	while (Char == 0 || Char == 10 || Char == 13);

	_rString += Char;

	while (!_rFile.EndOfStream())
	{
		_rFile.ReadNE(Char);

		if (Char == 10 || Char == 13)
			return;
		else if (Char)
			_rString += Char;
	}
}

// ----------------------------------------------------------------
// Name:		WriteLine
// Description: None
// ----------------------------------------------------------------
void NFramework::WriteLine(NFoo::COutputStream &_rFile, const CString &_String)
{
	_rFile.Write(_String.CStr(),_String.Length());
}
