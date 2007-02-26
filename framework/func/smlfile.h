// ----------------------------------------------------------------
// File: smlfile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_SMLFILE
#define FRAMEWORK_SMLFILE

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
	class CSMLFile;	

	//
	// Node
	//
	class CSMLProperty
	{
		friend class CSMLFile;

	public:
		CSMLProperty(const CString &);
		~CSMLProperty();

		const CString&		FindValue(const CString &)			const;
		const CSMLProperty&	FindSubNode(const CString &)		const;

		int					GetNumValues()						const	{ return m_Values.GetLength(); }
		int					GetNumSubNodes()					const	{ return m_Nodes.GetLength(); }
		const CString&		GetName()							const	{ return m_Name; }
		const CString&		GetValue(int i)						const	{ return m_Values[i]; }
		const CSMLProperty&	GetSubNode(int i)					const	{ return *m_Nodes[i]; }

	private:
		CString m_Name;
		TVector<CString> m_Values;
		TVector<CSMLProperty*> m_Nodes;
	};

	//
	// Simple Markup Language
	//
	class CSMLFile : public CSMLProperty
	{
		enum
		{
			TOKEN_IDENTIFIER	= 1,
			TOKEN_STRING		= 2,
			TOKEN_BEGIN			= 4,
			TOKEN_END			= 8
		};

	public:
		CSMLFile() : CSMLProperty("root") { }
		~CSMLFile();

		bool Read(NFoo::CInputStream &);
		bool Read(const CString &Filename);

	private:
		void ReportError(const CString &);
		int GetToken(NFoo::CInputStream &, CString &);

		uint32 m_CurrentLine;
	};

}

#endif
