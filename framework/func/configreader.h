// ----------------------------------------------------------------
// File: configreader.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_CONFIGREADER
#define FRAMEWORK_CONFIGREADER

#include <foo/func/filestream.h>
#include <framework/func/vector.h>
#include <framework/func/string.h>

/*
File:
	Blocks


Blocks:
	Block | Block, Blocks | NULL


Block:
	name <value0> <valueN>

or
	
	name <value0> <valueN>
	{
		Blocks
	}
or
	name
	{
		Blocks
	}

*/

namespace NFramework
{
	class CConfigReader;	

	//
	// Section
	//
	class CConfigSection
	{
		friend class CConfigReader;

	public:
		CConfigSection(const CString &);
		~CConfigSection();

		const CString&				FindValue(const CString &)							const;
		const CConfigSection&		FindSection(const CString &)						const;

		int							GetNumValues()										const	{ return m_Values.GetLength(); }
		int							GetNumSections()									const	{ return m_Sections.GetLength(); }
		const CString&				GetValue(int i)										const	{ return m_Values[i]; }
		const CConfigSection&		GetSection(int i)									const	{ return *m_Sections[i]; }
		const CString&				GetName()											const	{ return m_Name; }

	private:
		CString						m_Name;
		TVector<CString>			m_Values;
		TVector<CConfigSection*>	m_Sections;
	};

	//
	// Config Reader
	//
	class CConfigReader : public CConfigSection
	{
		enum
		{
			EToken_Identifier	= 1,
			EToken_Value		= 2,
			EToken_Begin		= 4,
			EToken_End			= 8
		};

	public:
		//
		CConfigReader() : CConfigSection("root") { }
		~CConfigReader();

		void						Clear();
		bool						Read(NFoo::CInputStream &);
		bool						Read(const CString &Filename);

	private:
		void						ReportError(const CString &);
		int							GetToken(NFoo::CInputStream &, CString &);

		uint32						m_CurrentLine;
	};

}

#endif
