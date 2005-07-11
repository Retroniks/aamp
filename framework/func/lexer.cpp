// ----------------------------------------------------------------
// File: lexer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/log.h>
#include "lexer.h"
#include "pattern.h"

using namespace NFramework;

//
CLexer::CLexical::CLexical()
{
}

//
CLexer::CLexical::CLexical(const CString &_String, int32 _ID) : m_ID(_ID)
{
	m_Pattern.Compile("^" + _String + "$");
}

//
CLexer::CLexical::~CLexical()
{
}
//
bool CLexer::CLexical::Matches(const CString &_String)
{
	return m_Pattern.Matches(_String);
}

// ----------------------------------------------------------------

//
CLexer::CLexer()
{
}

//
CLexer::~CLexer()
{
	m_Lexicals.DeleteAndClear();
}

//
void CLexer::LoadStream(NFoo::CInputStream &_Stream)
{
	m_Position = 0;
	m_CharStream.SetLength(_Stream.GetSize() + 1);
	m_CharStream.Last() = -1;

	_Stream.Read(m_CharStream.LinearAddress(),_Stream.GetSize());

	OnReset();
}

//
void CLexer::ClearPositionStack()
{
	m_PositionStack.Clear();
}

//
void CLexer::PushStreamPosition()
{
	m_PositionStack.InsertLast(m_Position);
}

//
bool CLexer::PopStreamPosition()
{
	if (m_PositionStack.Empty())
		return false;

	m_Position = m_PositionStack.Last();
	m_PositionStack.EraseLast();

	return true;
}

//
void CLexer::AddLexical(const CString &_Lex,int32 _ID)
{
	m_Lexicals.InsertLast(new CLexical(_Lex,_ID));
}

//
int32 CLexer::GetToken(CString &_Token)
{
	TVector<CLexical*> MatchedTokens = m_Lexicals, PrevTokens;
	CString LastToken;
	int8 Char;

	m_Token.Clear();
	m_CancelToken = false;

	while ((Char = m_CharStream[m_Position++]) != -1)
	{
		if (Char == '\r') // Stupid useless character
			continue;

		m_Token += Char;

		PrevTokens = MatchedTokens;

		for (int i = 0; i < MatchedTokens.Length(); i++)
		{
			if (!MatchedTokens[i]->Matches(m_Token))
				MatchedTokens.EraseByIndex(i--);
		}

		for (int i = 0; i < MatchedTokens.Length(); i++)
			NFoo::NLog::WriteF("%d, ",MatchedTokens[i]->ID());
		NFoo::NLog::WriteF("\n\n");

		if (MatchedTokens.Empty())
		{
			m_Position--;
			m_Token.EraseLast();
			_Token = m_Token;

			//
			for (int i = 0; i < PrevTokens.Length(); i++)
			{
				OnGotToken(m_Token,PrevTokens[i]->ID());

				if (m_CancelToken)
				{
					m_TokenID = GetToken(_Token);
					return m_TokenID;;
				}
				else
				{
					m_TokenID = PrevTokens[i]->ID();
					return m_TokenID;;
				}
			}

			OnGotToken(m_Token,EToken_Error);

			m_TokenID = EToken_Error;
			return EToken_Error;
		}
	}

	return -1;
}

//
int32 CLexer::LastToken(CString &_String)
{
	_String = m_Token;

	return m_TokenID;
}

//
void CLexer::CancelToken()
{
	m_CancelToken = true;
}
