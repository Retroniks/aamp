// ----------------------------------------------------------------
// File: propertyfile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_PROPERTYFILE
#define FRAMEWORK_PROPERTYFILE

#include <framework/base/vector.h>
#include <framework/base/string.h>
#include <framework/base/propertycontainer.h>

namespace NFramework
{
	class CInputStream;

	//
	// Property File
	//
	class CPropertyFile
	{
		enum EToken
		{
			T_IDENTIFIER		= 0x01,
			T_PROPERTY_TYPE		= 0x02,
			T_PROPERTY_VALUE	= 0x04,
			T_BRACKET_BEGIN		= 0x08,
			T_BRACKET_END		= 0x10,
			T_ASSIGN_OPERATOR	= 0x20,
			T_EOF				= 0x40
		};

	public:
		CPropertyFile();
		~CPropertyFile();

		bool Read(CInputStream &);
		bool Read(const CString &Filename);

		bool Write(COutputStream &, const CPropertyContainer &);		// Writes a binary property file
		bool Write(COutputStream &, const CStringPropertyContainer &);	// Writes a readable text property file

	private:
		void ReportError(int CurrentLine, const CString &);
		EToken GetToken(CInputStream &rStream, CString &rString, int &rCurrentLine);
	};

}

#endif
