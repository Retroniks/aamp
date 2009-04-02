// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: streamutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STREAMUTIL
#define FRAMEWORK_STREAMUTIL

#include <framework/base/base.h>

namespace NFramework
{
	class CString;
	class CInputStream;
	class COutputStream;

	namespace NStreamUtil
	{
		void ReadLine(CInputStream &, CString &);
		void ReadStream(CInputStream &, CString &);
		void ReadStreamAsText(CInputStream &, CString &);

		void WriteString(COutputStream &, const char *);
		void WriteString(COutputStream &, const CString &);
		void WriteNewLine(COutputStream &);
	}
}

#endif
