// ----------------------------------------------------------------
// File: configreader.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __CONFIGPARSER_H__
#define __CONFIGPARSER_H__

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

		int							NumValues()											const	{ return m_Values.Length(); }
		int							NumSections()										const	{ return m_Sections.Length(); }
		const CString&				Value(int i)										const	{ return m_Values[i]; }
		const CConfigSection&		Section(int i)										const	{ return *m_Sections[i]; }
		const CString&				Name()												const	{ return m_Name; }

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

		void							Clear();
		bool							Parse(const CString &);

	private:
		void							ReportError(const CString &);
		int								GetToken(CString &);

		uint32							m_CurrentLine;
		CString							m_Filename;
		NFoo::CFileReader				m_File;
	};

}

#endif
