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

	namespace NIOUtils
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
