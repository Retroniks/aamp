// ----------------------------------------------------------------
// File: staticstring.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "staticstring.h"
#include "string.h"

// ----------------------------------------------------------------
// Function:	FStaticString
// Description: N/A
// ----------------------------------------------------------------
FStaticString::FStaticString()
{
	m_pString = nullptr;
}

// ----------------------------------------------------------------
// Function:	FStaticString
// Description: N/A
// ----------------------------------------------------------------
FStaticString::FStaticString(const char* pString)
{
	m_pString = pString;
	F_ASSERT(m_pString != nullptr);
}

// ----------------------------------------------------------------
// Function:	FStaticString
// Description: N/A
// ----------------------------------------------------------------
FStaticString::FStaticString(const FStaticString& String)
{
	m_pString = String.GetPtr();
	F_ASSERT(m_pString != nullptr);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
void FStaticString::operator = (const char* pString)
{
	m_pString = pString;
	F_ASSERT(m_pString != nullptr);
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
void FStaticString::operator = (const FStaticString& String)
{
	m_pString = String.m_pString;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
bool FStaticString::operator == (const FStaticString& String) const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::Compare(m_pString, String.m_pString) == 0;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: N/A
// ----------------------------------------------------------------
bool FStaticString::operator != (const FStaticString& String) const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::Compare(m_pString, String.m_pString) != 0;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
char FStaticString::operator [] (int i) const
{
	F_ASSERT(m_pString != nullptr);
	F_ASSERT(i >= 0 && i < GetLength());

	return m_pString[i];
}

// ----------------------------------------------------------------
// Function:	ParseInt32
// Description: N/A
// ----------------------------------------------------------------
int32 FStaticString::ParseInt32() const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::ParseInt32(m_pString);
}

// ----------------------------------------------------------------
// Function:	ParseInt64
// Description: N/A
// ----------------------------------------------------------------
int64 FStaticString::ParseInt64() const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::ParseInt64(m_pString);
}

// ----------------------------------------------------------------
// Function:	ParseBool
// Description: N/A
// ----------------------------------------------------------------
bool FStaticString::ParseBool() const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::ParseBool(m_pString);
}

// ----------------------------------------------------------------
// Function:	ParseFloat
// Description: N/A
// ----------------------------------------------------------------
fp32 FStaticString::ParseFloat() const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::ParseFloat(m_pString);
}

// ----------------------------------------------------------------
// Function:	GetLength
// Description: N/A
// ----------------------------------------------------------------
int FStaticString::GetLength() const
{
	F_ASSERT(m_pString != nullptr);
	return FStringTools::Length(m_pString);
}
