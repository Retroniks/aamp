// ----------------------------------------------------------------
// File: stringio.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STRINGIO
#define FRAMEWORK_STRINGIO

#include <foo/func/stream.h>
#include <framework/func/string.h>

namespace NFramework
{
	void ReadFile(NFoo::CInputStream &, CString &);
	void ReadTextFile(NFoo::CInputStream &, CString &);
	void ReadLine(NFoo::CInputStream &, CString &);
	void WriteLine(NFoo::COutputStream &, const CString &);
}

#endif
