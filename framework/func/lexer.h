// ----------------------------------------------------------------
// File: lexer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __LEXER_H__
#define __LEXER_H__

#include <foo/func/stream.h>
#include "pattern.h"
#include "string.h"

//
namespace NFramework
{

	//
	class CLexer
	{
		//
		class CLexical
		{
		public:
			CLexical();
			CLexical(const CString &_String, int32 _ID);
			~CLexical();

			bool			Matches(const CString &_String);
			int32			ID() const { return m_ID; }

		private:
			int32			m_ID;
			CRegExp			m_Pattern;
		};

	public:
		// 0xFFFF and above are reserved tokens
		enum
		{
			EEndOfStream	= -1,
			EToken_None		= 0xFFFF,
			EToken_Error,
			EToken_NL, 
			EToken_SP
		};

		CLexer();
		~CLexer();

		void				LoadStream(NFoo::CInputStream &);
		void				ClearPositionStack();
		void				PushStreamPosition();
		bool				PopStreamPosition();

		void				AddLexical(const CString &,int32);
		int32				GetToken(CString &);
		int32				LastToken(CString &);

	protected:
		void				CancelToken();

		//
		virtual void		OnReset() pure;
		virtual void		OnGotToken(const CString &,int32) pure;

	private:
		bool				m_CancelToken;

		int32				m_Position;
		CString				m_CharStream;
		TVector<CLexical*>	m_Lexicals;
		TVector<int32>		m_PositionStack;
		CString				m_Token;
		int32				m_TokenID;
	};

}

#endif
