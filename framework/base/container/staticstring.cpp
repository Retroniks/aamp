// ----------------------------------------------------------------
// File: staticstring.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "staticstring.h"
#include "string.h"

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
bool FStaticString::operator == (const FStaticString& String) const
{
	return FStringTools::Compare(m_pString, String.m_pString) == 0;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: N/A
// ----------------------------------------------------------------
bool FStaticString::operator != (const FStaticString& String) const
{
	return FStringTools::Compare(m_pString, String.m_pString) != 0;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
char FStaticString::operator [] (int i) const
{
	F_ASSERT(i >= 0 && i < GetLength());
	return m_pString[i];
}

// ----------------------------------------------------------------
// Function:	ParseInt32
// Description: N/A
// ----------------------------------------------------------------
int32 FStaticString::ParseInt32() const
{
	return FStringTools::ParseInt32(m_pString);
}

// ----------------------------------------------------------------
// Function:	ParseInt64
// Description: N/A
// ----------------------------------------------------------------
int64 FStaticString::ParseInt64() const
{
	return FStringTools::ParseInt64(m_pString);
}

// ----------------------------------------------------------------
// Function:	ParseBool
// Description: N/A
// ----------------------------------------------------------------
bool FStaticString::ParseBool() const
{
	return FStringTools::ParseBool(m_pString);
}

// ----------------------------------------------------------------
// Function:	ParseFloat
// Description: N/A
// ----------------------------------------------------------------
fp32 FStaticString::ParseFloat() const
{
	return FStringTools::ParseFloat(m_pString);
}

// ----------------------------------------------------------------
// Function:	GetLength
// Description: N/A
// ----------------------------------------------------------------
int FStaticString::GetLength() const
{
	return FStringTools::Length(m_pString);
}
