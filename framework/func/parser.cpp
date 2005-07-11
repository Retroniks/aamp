// ----------------------------------------------------------------
// File: parser.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/log.h>
#include "parser.h"

using namespace NFramework;

//
CParser::CRule::CRule(const CString &_Name,const CString &_Rules)
{
	int Index = 0;

	m_Name = _Name;

	m_SubRules.Increase();

	TVector<CString> Words;

	_Rules.Explode(Words);

	for (int i = 0; i < Words.Length(); i++)
	{
		if (Words[i] == "|")
			m_SubRules.Increase();
		else
			m_SubRules.Last().InsertLast(Words[i]);
	}
}

// ----------------------------------------------------------------

//
CParser::CParser()
{
	m_pLexer = NULL;
}

//
CParser::~CParser()
{
	m_Tokens.DeleteAndClear();
	m_Rules.DeleteAndClear();
}

//
void CParser::SetLexer(CLexer &_Lexer)
{
	m_pLexer = &_Lexer;
}

//
void CParser::AddToken(const int8 *_pString,int32 _ID)
{
	m_TokenIDs.Insert(_pString,_ID);
}

//
void CParser::AddRule(const CString &_Name,const CString &_Rules)
{
	m_Rules.Insert(_Name.CStr(),new CRule(_Name,_Rules));
}

//
bool CParser::Init()
{
	if (!m_Rules.Exists("#"))
		return false;

	m_iCurrentToken = 0;

	OnReset();

    return true;
}

//
void CParser::GetToken()
{
	m_pCurrentToken = m_Tokens[m_iCurrentToken++];
	m_pNextToken = m_Tokens[m_iCurrentToken];
}

//
void CParser::FetchTokens()
{
	// Read tokens
	CToken *pToken;

	do
	{
		pToken = new CToken;

		do
		{
			pToken->m_ID = m_pLexer->GetToken(pToken->m_Name);
		} while (pToken->m_ID == CLexer::EToken_None || pToken->m_ID == CLexer::EToken_SP || pToken->m_ID == CLexer::EToken_NL);

		m_Tokens.InsertLast(pToken);
	} while (pToken->m_ID != CLexer::EEndOfStream);
}

//
bool CParser::Parse()
{
	if (!Init())
		return false;

	FetchTokens();

	if (!ParseRule(m_Rules["#"]))
		OnError(CString().Format("unexpected token: %s", m_pCurrentToken->m_Name.CStr()));

	return true;
}

//
bool CParser::ParseRule(CRule *_pRule)
{
	for (int i = 0; i < _pRule->m_SubRules.Length(); i++)
	{
		bool Match = true;

		for (int j = 0; j < _pRule->m_SubRules[i].Length(); j++)
		{
			// Rule
			if (_pRule->m_SubRules[i][j][0] == '#')
			{
				if (!ParseRule(m_Rules[_pRule->m_SubRules[i][j].CStr()]))
				{
					Match = false;
					break;
				}
			}
			// Nothing
			else if (_pRule->m_SubRules[i][j][0] == '$')
			{
//				GetToken();
			}
			// Token
			else
			{
				GetToken();

				if (m_pCurrentToken->m_ID != m_TokenIDs[_pRule->m_SubRules[i][j].CStr()])
				{
					m_iCurrentToken -= j + 1;
					Match = false;
					break;
				}
			}
		}

		if (Match)
			return true;
	}

	return false;
}
