// ----------------------------------------------------------------
// File: string.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include <framework/base/staticstring.h>
#include "string.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Function:	CString
// Description: None
// ----------------------------------------------------------------
CString::CString()
{
	m_Array.PushBack(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Function:	CString
// Description: None
// ----------------------------------------------------------------
CString::CString(const char *pString) : m_Array(pString, StringLength(pString)+1)
{
}

// ----------------------------------------------------------------
// Function:	CString
// Description: None
// ----------------------------------------------------------------
CString::CString(const CString &String) : m_Array(String.m_Array)
{
}

// ----------------------------------------------------------------
// Function:	CString
// Description: None
// ----------------------------------------------------------------
NFramework::CString::CString(const CStaticString &String) : m_Array(String.GetPointer(), String.GetLength()+1)
{
}

// ----------------------------------------------------------------
// Function:	~CString
// Description: None
// ----------------------------------------------------------------
CString::~CString()
{
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: None
// ----------------------------------------------------------------
void CString::operator = (const CString &String)
{
	m_Array = String.m_Array;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: None
// ----------------------------------------------------------------
bool CString::operator == (const char *s) const
{
	return StringCompare(GetPointer(), s) == 0;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: None
// ----------------------------------------------------------------
bool CString::operator == (const CString &s) const
{
	if (GetLength() != s.GetLength())
		return false;

	return StringCompare(GetPointer(), s.GetPointer()) == 0;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: None
// ----------------------------------------------------------------
bool CString::operator != (const CString &String) const
{
	return !(*this == String);
}

// ----------------------------------------------------------------
// Function:	~CString
// Description: None
// ----------------------------------------------------------------
bool CString::operator < (const CString &s) const
{
	return StringCompare(GetPointer(), s.GetPointer()) < 0;
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: None
// ----------------------------------------------------------------
CString CString::operator + (char Char) const
{
	CString Copy = *this;

	Copy.m_Array.PopBack();
	Copy.m_Array.PushBack(Char);
	Copy.m_Array.PushBack(0);

	return Copy;
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: None
// ----------------------------------------------------------------
CString CString::operator + (const CString &String) const
{
	CString Copy = *this;

	Copy.m_Array.PopBack();
	Copy.m_Array.Concat(String.m_Array);

	return Copy;
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: None
// ----------------------------------------------------------------
void CString::operator += (char Char)
{
	m_Array.PopBack(); // Remove traling zero
	m_Array.PushBack(Char);
	m_Array.PushBack(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: None
// ----------------------------------------------------------------
void CString::operator += (const CString &String)
{
	m_Array.PopBack(); // Remove traling zero
	m_Array.Concat(String.m_Array);
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: None
// ----------------------------------------------------------------
char& CString::operator [] (int i)
{
	FW_ASSERT(i >= 0 && i < GetLength());

	return m_Array[i];
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: None
// ----------------------------------------------------------------
char CString::operator [] (int i) const
{
	FW_ASSERT(i >= 0 && i < GetLength());

	return m_Array[i];
}

// ----------------------------------------------------------------
// Function:	BeginsWith
// Description: None
// ----------------------------------------------------------------
bool CString::BeginsWith(const CString &String) const
{
	if (String.GetLength() > GetLength())
		return false;

	for (int i = 0; i < String.GetLength(); i++)
		if (m_Array[i] != String[i])
			return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	InsertAt
// Description: None
// ----------------------------------------------------------------
void NFramework::CString::InsertAt(int Index, int Char)
{
	m_Array.InsertAt(Index, Char);
}

// ----------------------------------------------------------------
// Function:	RemoveAt
// Description: None
// ----------------------------------------------------------------
void CString::RemoveAt(int i)
{
	FW_ASSERT(i >= 0 && i < GetLength());

	m_Array.RemoveAt(i);
}

// ----------------------------------------------------------------
// Function:	PopBack
// Description: None
// ----------------------------------------------------------------
void CString::PopBack()
{
	if (GetLength() > 0)
	{
		m_Array.PopBack();
		m_Array.PopBack();
		m_Array.PushBack(0);
	}
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: None
// ----------------------------------------------------------------
void CString::Clear()
{
	m_Array.Clear();
	m_Array.PushBack(0);
}

// ----------------------------------------------------------------
// Function:	SetLength
// Description: None
// ----------------------------------------------------------------
void CString::SetLength(int Size)
{
	m_Array.PopBack();
	m_Array.SetSize(Size);
	m_Array.PushBack(0);
}

// ----------------------------------------------------------------
// Function:	IsEmpty
// Description: None
// ----------------------------------------------------------------
bool CString::IsEmpty() const
{
	return GetLength() == 0;
}

// ----------------------------------------------------------------
// Function:	IsNotEmpty
// Description: None
// ----------------------------------------------------------------
bool CString::IsNotEmpty() const
{
	return GetLength() > 0;
}

// ----------------------------------------------------------------
// Function:	IsValidIndex
// Description: None
// ----------------------------------------------------------------
bool NFramework::CString::IsValidIndex(int Index) const
{
	return Index >= 0 && Index < GetLength();
}

// ----------------------------------------------------------------
// Function:	Format
// Description: None
// ----------------------------------------------------------------
const CString& CString::Format(const char *pFormat,...)
{
	char pBuffer[1024];

	Clear();
	StringFormatPtr(pBuffer, 1024, &pFormat);

	m_Array.PopBack();
	m_Array.Concat(pBuffer, StringLength(pBuffer));
	m_Array.PushBack(0);

	return *this;
}

// ----------------------------------------------------------------
// Function:	Trim
// Description: None
// ----------------------------------------------------------------
void CString::Trim()
{
	while (GetLength() > 0 && (GetFirst() == ' ' || GetFirst() == '\t'))
		RemoveAt(0);

	while (GetLength() > 0 && (GetLast() == ' ' || GetLast() == '\t'))
		PopBack();
}

// ----------------------------------------------------------------
// Function:	Find
// Description: None
// ----------------------------------------------------------------
int CString::Find(char Char, int Start) const
{
	if (IsValidIndex(Start))
	{
		for (int i = Start; i < GetLength(); i++)
			if (m_Array[i] == Char)
				return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	FindReverse
// Description: None
// ----------------------------------------------------------------
int CString::FindReverse(char Char, int Start) const
{
	if (Start == -1)
		Start = GetLength() - 1;

	if (IsValidIndex(Start))
	{
		for (int i = Start+1; i--;)
			if (m_Array[i] == Char)
				return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	Find
// Description: None
// ----------------------------------------------------------------
int CString::Find(const CString &String, int Start) const
{
	for (int i = Start; i <= GetLength() - String.GetLength(); i++)
	{
		bool bFound = true;

		for (int j = 0; j < String.GetLength(); j++)
			if (m_Array[i + j] != String[j])
			{
				bFound = false;
				break;
			}

		if (bFound)
			return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	Replace
// Description: None
// ----------------------------------------------------------------
bool CString::Replace(const CString &Replace, const CString &With)
{
	bool bReplaced = false;

	for (;;)
	{
		int Pos = Find(Replace);

		if (Pos == -1)
			return bReplaced;

		m_Array.PopBack();

		for (int i = 0; i < Replace.GetLength(); i++)
			m_Array.RemoveAt(Pos);

		for (int i = 0; i < With.GetLength(); i++)
			m_Array.InsertAt(Pos++, With[i]);

		m_Array.PushBack(0);

		bReplaced = true;
	}

	return bReplaced;
}

// ----------------------------------------------------------------
// Function:	RemoveAll
// Description: None
// ----------------------------------------------------------------
void CString::RemoveAll(char Char)
{
	for (int i = 0; i < GetLength(); i++)
		if (m_Array[i] == Char)
			m_Array.RemoveAt(i--);
}

// ----------------------------------------------------------------
// Function:	GetInt
// Description: None
// ----------------------------------------------------------------
int CString::GetInt() const
{
	if (m_Array.IsEmpty())
		return 0; // Hmm

	return StringGetInt(GetPointer());
}

// ----------------------------------------------------------------
// Function:	GetFloat
// Description: None
// ----------------------------------------------------------------
fp32 CString::GetFloat() const
{
	if (m_Array.IsEmpty())
		return 0.0f; // Hmm

	return StringGetFloat(GetPointer());
}

// ----------------------------------------------------------------
// Function:	GetBool
// Description: None
// ----------------------------------------------------------------
bool CString::GetBool() const
{
	if (*this == "true")
		return true;
	else if (*this == "false")
		return false;
	else
        return GetInt() != 0;
}

// ----------------------------------------------------------------
// Function:	GetLowerCase
// Description: None
// ----------------------------------------------------------------
CString CString::GetLowerCase() const
{
	CString String = *this;

	for (int i = 0; i < GetLength(); i++)
		if (String[i] >= 'A' && String[i] <= 'Z')
			String[i] += 'a' - 'A';

	return String;
}

// ----------------------------------------------------------------
// Function:	GetUpperCase
// Description: None
// ----------------------------------------------------------------
CString CString::GetUpperCase() const
{
	CString String = *this;

	for (int i = 0; i < GetLength(); i++)
		if (String[i] >= 'a' && String[i] <= 'z')
			String[i] -= 'a' - 'A';

	return String;
}

// ----------------------------------------------------------------
// Function:	GetSubString
// Description: None
// ----------------------------------------------------------------
CString CString::GetSubString(int iStart, int iEnd) const
{
	CString SubString;

	int Length = GetLength();

	if (iEnd < 0 || iEnd > Length)
		iEnd = Length;

	for (int i = iStart; i < iEnd; i++)
		SubString += m_Array[i];

	return SubString;
}

// ----------------------------------------------------------------
// Function:	Split
// Description: None
// ----------------------------------------------------------------
void CString::Split(TArray<CString> &rSubStrings, char Seperator) const
{
	int Index = 0;			

	while (Index < GetLength())
	{
		while (m_Array[Index] == Seperator)
			if (++Index >= GetLength())
				return;

		CString SubString;

		while (Index < GetLength() && m_Array[Index] != Seperator)
			SubString += m_Array[Index++];

		rSubStrings.PushBack(SubString);
	}
}

// ----------------------------------------------------------------
// Function:	GetFirstSubString
// Description: None
// ----------------------------------------------------------------
CString CString::GetFirstSubString(char Seperator) const
{
	CString SubString;
	int Index = 0;			

	while (m_Array[Index] == Seperator)
		if (++Index >= GetLength())
			return SubString;

	while (Index < GetLength() && m_Array[Index] != Seperator)
		SubString += m_Array[Index++];

	return SubString;
}

// ----------------------------------------------------------------
// Function:	GetLastSubString
// Description: None
// ----------------------------------------------------------------
CString CString::GetLastSubString(char Seperator) const
{
	CString SubString;
	int Index = 0;			

	while (Index < GetLength())
	{
		SubString = "";

		while (m_Array[Index] == Seperator)
			if (++Index >= GetLength())
				return SubString;

		while (Index < GetLength() && m_Array[Index] != Seperator)
			SubString += m_Array[Index++];
	}

	return SubString;
}
