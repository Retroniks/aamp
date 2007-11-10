// ----------------------------------------------------------------
// File: stringio.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STRINGIO
#define FRAMEWORK_STRINGIO

namespace NFramework
{
	class CString;
	class CInputStream;
	class COutputStream;

	void ReadFile(CInputStream &, CString &);
	void ReadTextFile(CInputStream &, CString &);
	void ReadLine(CInputStream &, CString &);
	void WriteLine(COutputStream &, const CString &);
}

#endif
