// ----------------------------------------------------------------
// File: stringview.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "staticstring.h"
#include "string.h"
#include "stringtools.h"
#include "stringview.h"

// ----------------------------------------------------------------
// Function:	FStringView
// Description:	N/A
// ----------------------------------------------------------------
FStringView::FStringView()
{
	m_pString = "";
	m_Length = 0;
}

// ----------------------------------------------------------------
// Function:	FStringView
// Description:	N/A
// ----------------------------------------------------------------
FStringView::FStringView(const char* pString)
{
	F_ASSERT(pString != nullptr);
	m_pString = pString;
	m_Length = FStringTools::Length(pString);
}

// ----------------------------------------------------------------
// Function:	FStringView
// Description:	N/A
// ----------------------------------------------------------------
FStringView::FStringView(const char* pString, int Length)
{
	F_ASSERT(pString != nullptr);
	F_ASSERT(Length >= 0);
	m_pString = pString;
	m_Length = Length;
}

// ----------------------------------------------------------------
// Function:	FStringView
// Description:	N/A
// ----------------------------------------------------------------
FStringView::FStringView(const FString& String)
{
	m_pString = String.GetPtr();
	m_Length = String.GetLength();
}

// ----------------------------------------------------------------
// Function:	FStringView
// Description:	N/A
// ----------------------------------------------------------------
FStringView::FStringView(const FStaticString& String)
{
	m_pString = String.GetPtr();
	m_Length = String.GetLength();
}

// ----------------------------------------------------------------
// Function:	Slice
// Description:	N/A
// ----------------------------------------------------------------
FStringView FStringView::Slice(int iStart, int Length) const
{
	F_ASSERT(iStart >= 0 && iStart <= m_Length);
	F_ASSERT(Length >= 0 && iStart + Length <= m_Length);
	return FStringView(m_pString + iStart, Length);
}

// ----------------------------------------------------------------
// Function:	SliceFrom
// Description:	N/A
// ----------------------------------------------------------------
FStringView FStringView::SliceFrom(int iStart) const
{
	F_ASSERT(iStart >= 0 && iStart <= m_Length);
	return FStringView(m_pString + iStart, m_Length - iStart);
}

// ----------------------------------------------------------------
// Function:	SliceFirst
// Description:	N/A
// ----------------------------------------------------------------
FStringView FStringView::SliceFirst(int Length) const
{
	F_ASSERT(Length >= 0 && Length <= m_Length);
	return FStringView(m_pString, Length);
}

// ----------------------------------------------------------------
// Function:	SliceLast
// Description:	N/A
// ----------------------------------------------------------------
FStringView FStringView::SliceLast(int Length) const
{
	F_ASSERT(Length >= 0 && Length <= m_Length);
	return FStringView(m_pString + m_Length - Length, Length);
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
int FStringView::Find(FStringView String, int iStart) const
{
	return FStringTools::Find(*this, String, iStart);
}

// ----------------------------------------------------------------
// Function:	FindCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
int FStringView::FindCaseInsensitive(FStringView String, int iStart) const
{
	return FStringTools::FindCaseInsensitive(*this, String, iStart);
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
int FStringView::Find(char Char, int iStart) const
{
	return FStringTools::Find(*this, Char, iStart);
}

// ----------------------------------------------------------------
// Function:	FindReverse
// Description:	N/A
// ----------------------------------------------------------------
int FStringView::FindReverse(char Char, int iStart) const
{
	return FStringTools::FindReverse(*this, Char, iStart);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description:	N/A
// ----------------------------------------------------------------
int FStringView::Compare(FStringView Other) const
{
	return FStringTools::Compare(*this, Other);
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
int FStringView::CompareCaseInsensitive(FStringView Other) const
{
	return FStringTools::CompareCaseInsensitive(*this, Other);
}

// ----------------------------------------------------------------
// Function:	ToString
// Description:	N/A
// ----------------------------------------------------------------
FString FStringView::ToString() const
{
	return FString(m_pString, m_Length);
}

// ----------------------------------------------------------------
// Function:	GetFirst
// Description:	N/A
// ----------------------------------------------------------------
const char& FStringView::GetFirst() const
{
	F_ASSERT(m_Length > 0);
	return m_pString[0];
}

// ----------------------------------------------------------------
// Function:	GetLast
// Description:	N/A
// ----------------------------------------------------------------
const char& FStringView::GetLast() const
{
	F_ASSERT(m_Length > 0);
	return m_pString[m_Length - 1];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
const char& FStringView::operator [] (int iIndex) const
{
	F_ASSERT(IsValidIndex(iIndex));
	return m_pString[iIndex];
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
bool operator == (FStringView A, FStringView B)
{
	return A.Compare(B) == 0;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description:	N/A
// ----------------------------------------------------------------
bool operator != (FStringView A, FStringView B)
{
	return A.Compare(B) != 0;
}

// ----------------------------------------------------------------
// Function:	operator <
// Description:	N/A
// ----------------------------------------------------------------
bool operator < (FStringView A, FStringView B)
{
	return A.Compare(B) < 0;
}

// ----------------------------------------------------------------
// Function:	operator >
// Description:	N/A
// ----------------------------------------------------------------
bool operator > (FStringView A, FStringView B)
{
	return A.Compare(B) > 0;
}
