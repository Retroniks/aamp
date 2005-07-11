// ----------------------------------------------------------------
// File: pattern.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "pattern.h"
#include "regex/pcreposix.h"

using namespace NFramework;

//
CRegExp::CRegExp()
{
	m_pRegEx = new regex_t;
}

//
CRegExp::CRegExp(const CString &_Pattern)
{
	m_pRegEx = new regex_t;

	if (!Compile(_Pattern))
		// throw
		;
}

//
CRegExp::~CRegExp()
{
	if (m_pRegEx)
	{
		regfree(m_pRegEx);
		delete m_pRegEx;
	}
}

//
bool CRegExp::Compile(const CString & _Pattern) 
{
	if (regcomp(m_pRegEx,_Pattern.CStr(),REG_NOSUB | REG_EXTENDED) == 0)
		return true;

	return false;
}

//
bool CRegExp::Matches(const CString &_Str)
{
	if (regexec(m_pRegEx,_Str.CStr(),0,0,0) == 0)
		return true;

	return false;
}
