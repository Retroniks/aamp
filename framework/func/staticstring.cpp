// ----------------------------------------------------------------
// File: staticstring.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include "staticstring.h"

using namespace NFramework;

CStaticString::CStaticString()
{
	m_pString = 0x0;
}

CStaticString::CStaticString(const int8 *pString)
{
	m_pString = pString;
	Assert(m_pString != 0x0);
}

CStaticString::CStaticString(const CStaticString &String)
{
	m_pString = String.GetPointer();
	Assert(m_pString != 0x0);
}

void CStaticString::operator = (const int8 *pString)
{
	m_pString = pString;
	Assert(m_pString != 0x0);
}

void CStaticString::operator = (const CStaticString &String)
{
	m_pString = String.GetPointer();
	Assert(m_pString != 0x0);
}

bool CStaticString::operator == (const CStaticString &String) const
{
	Assert(m_pString != 0x0);
	return NFoo::StringCompare(m_pString, String.m_pString) == 0;
}

bool CStaticString::operator != (const CStaticString &String) const
{
	Assert(m_pString != 0x0);
	return NFoo::StringCompare(m_pString, String.m_pString) != 0;
}

int8 CStaticString::operator [] (int i) const
{
#ifdef FOO_MODE_DEBUG
	Assert(m_pString != 0x0);
	Assert(i >= 0 && i < GetLength());
#endif

	return m_pString[i];
}

int CStaticString::GetInt() const
{
	Assert(m_pString != 0x0);
	return NFoo::StringGetInt(m_pString);
}

//
fp32 CStaticString::GetFloat() const
{
	Assert(m_pString != 0x0);
	return NFoo::StringGetFloat(m_pString);
}

bool CStaticString::GetBool() const
{
	Assert(m_pString != 0x0);
	if (*this == "true")
		return true;
	else if (*this == "false")
		return false;
	else
        return GetInt() != 0;
}

int CStaticString::GetLength() const
{
	Assert(m_pString != 0x0);
	return NFoo::StringLength(m_pString);
}
