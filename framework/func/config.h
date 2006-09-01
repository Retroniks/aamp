// ----------------------------------------------------------------
// File: config.h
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
	class CConfig;	

	//
	// Node
	//
	class CConfigNode
	{
		friend class CConfig;

	public:
		CConfigNode(const CString &);
		~CConfigNode();

		const CString&			FindValue(const CString &)							const;
		const CConfigNode&		FindSubNode(const CString &)						const;

		int						GetNumValues()										const	{ return m_Values.GetLength(); }
		int						GetNumSubNodes()									const	{ return m_Nodes.GetLength(); }
		const CString&			GetName()											const	{ return m_Name; }
		const CString&			GetValue(int i)										const	{ return m_Values[i]; }
		const CConfigNode&		GetSubNode(int i)									const	{ return *m_Nodes[i]; }

	private:
		CString					m_Name;
		TVector<CString>		m_Values;
		TVector<CConfigNode*>	m_Nodes;
	};

	//
	// Config
	//
	class CConfig : public CConfigNode
	{
		enum
		{
			TOKEN_IDENTIFIER	= 1,
			TOKEN_STRING		= 2,
			TOKEN_BEGIN			= 4,
			TOKEN_END			= 8
		};

	public:
		CConfig() : CConfigNode("root") { }
		~CConfig();

		bool					Read(NFoo::CInputStream &);
		bool					Read(const CString &Filename);

	private:
		void					ReportError(const CString &);
		int						GetToken(NFoo::CInputStream &, CString &);

		uint32					m_CurrentLine;
	};

}

#endif
