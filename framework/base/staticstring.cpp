// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: staticstring.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "staticstring.h"
#include "libc.h"

using namespace NFramework;

CStaticString::CStaticString()
{
	m_pString = 0x0;
}

CStaticString::CStaticString(const char *pString)
{
	m_pString = pString;
	F_ASSERT(m_pString != 0x0);
}

CStaticString::CStaticString(const CStaticString &String)
{
	m_pString = String.GetPointer();
	F_ASSERT(m_pString != 0x0);
}

void CStaticString::operator = (const char *pString)
{
	m_pString = pString;
	F_ASSERT(m_pString != 0x0);
}

void CStaticString::operator = (const CStaticString &String)
{
	m_pString = String.GetPointer();
	F_ASSERT(m_pString != 0x0);
}

bool CStaticString::operator == (const CStaticString &String) const
{
	F_ASSERT(m_pString != 0x0);
	return StringCompare(m_pString, String.m_pString) == 0;
}

bool CStaticString::operator != (const CStaticString &String) const
{
	F_ASSERT(m_pString != 0x0);
	return StringCompare(m_pString, String.m_pString) != 0;
}

char CStaticString::operator [] (int i) const
{
	F_ASSERT(m_pString != 0x0);
	F_ASSERT(i >= 0 && i < GetLength());

	return m_pString[i];
}

int CStaticString::GetInt() const
{
	F_ASSERT(m_pString != 0x0);
	return StringGetInt(m_pString);
}

fp32 CStaticString::GetFloat() const
{
	F_ASSERT(m_pString != 0x0);
	return StringGetFloat(m_pString);
}

bool CStaticString::GetBool() const
{
	F_ASSERT(m_pString != 0x0);
	if (*this == "true")
		return true;
	else if (*this == "false")
		return false;
	else
        return GetInt() != 0;
}

int CStaticString::GetLength() const
{
	F_ASSERT(m_pString != 0x0);
	return StringLength(m_pString);
}
