// ----------------------------------------------------------------
// File: stringio.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_STRINGIO_
#define _FRAMEWORK_STRINGIO_

#include <foo/func/stream.h>
#include <framework/func/string.h>

namespace NFramework
{

	void ReadTextFile(NFoo::CInputStream &, CString &);
	void ReadLine(NFoo::CInputStream &, CString &);
	void WriteLine(NFoo::COutputStream &, const CString &);

}

#endif
