// ----------------------------------------------------------------
// File: parser.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __PARSER_H__
#define __PARSER_H__

#include <foo/func/stream.h>
#include "hash.h"
#include "string.h"
#include "lexer.h"

//
namespace NFramework
{

	//
	// LL(1) Parser
	//
	class CParser
	{
		//
		class CRule
		{
		public:
			CRule(const CString &,const CString &);

			const CString&			Name()													const	{ return m_Name; }

			CString					m_Name;
			TVector< TVector<CString> > m_SubRules;
		};

		//
		class CToken
		{
		public:
			CToken() { }
			CToken(int32 _ID,const CString &_Name) : m_ID(_ID), m_Name(_Name) { }

			int32					m_ID;
			CString					m_Name;
		};

	public:
		//
		CParser();
		~CParser();

		void						SetLexer(CLexer &);
		void						AddToken(const int8 *,int32);
		void						AddRule(const CString &,const CString &);

		bool						Parse();

	protected:
		//
		virtual void				OnReset() pure;
		virtual void				OnError(const CString &) pure;

		//
		CLexer*						Lexer()															{ return m_pLexer; }

	private:
		bool						Init();
		bool						ParseRule(CRule *);
		void						FetchTokens();
		void						GetToken();

		//
		int32						m_iCurrentToken;
		CToken*						m_pCurrentToken;
		CToken*						m_pNextToken;
		TVector<CToken*>			m_Tokens;

		THash<const int8 *,int32>	m_TokenIDs;
		THash<const int8*,CRule*>	m_Rules;
		CLexer*						m_pLexer;
	};

}

#endif
