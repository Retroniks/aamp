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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CStreamUtil
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CStreamUtil
	{
	public:
		static void ReadLine(CInputStream &, CString &);
		static void ReadStream(CInputStream &, CString &);
		static void ReadStreamAsText(CInputStream &, CString &);

		static void WriteLine(COutputStream &, const CString &);
		static void WriteString(COutputStream &, const char *);
		static void WriteString(COutputStream &, const CString &);
		static void WriteNewLine(COutputStream &);

		static void WriteStringBinary(COutputStream &, const char *);
		static void WriteStringBinary(COutputStream &, const CString &);
		static void ReadStringBinary(CInputStream &, CString &);
	};
}

#endif
