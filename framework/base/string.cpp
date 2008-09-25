// ----------------------------------------------------------------
// File: string.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include <framework/base/memory.h>
#include <framework/base/staticstring.h>
#include "string.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
CString::CString()
{
	m_Array.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
CString::CString(const char *pString) : m_Array(pString, StringLength(pString))
{
	m_Array.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
CString::CString(const CString &String)
{
	m_Array = String.m_Array;
}

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
NFramework::CString::CString(const CStaticString &String)
{
	m_Array.InsertLast(String.GetPointer(), String.GetLength());
	m_Array.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		~CString
// Description: None
// ----------------------------------------------------------------
CString::~CString()
{
}

// ----------------------------------------------------------------
// Name:		operator =
// Description: None
// ----------------------------------------------------------------
void CString::operator = (const CString &String)
{
	m_Array = String.m_Array;
}

// ----------------------------------------------------------------
// Name:		operator ==
// Description: None
// ----------------------------------------------------------------
bool CString::operator == (const char *s) const
{
	return StringCompare(GetPointer(), s) == 0;
}

// ----------------------------------------------------------------
// Name:		operator ==
// Description: None
// ----------------------------------------------------------------
bool CString::operator == (const CString &s) const
{
	if (GetLength() != s.GetLength())
		return false;

	return StringCompare(GetPointer(), s.GetPointer()) == 0;
}

// ----------------------------------------------------------------
// Name:		operator !=
// Description: None
// ----------------------------------------------------------------
bool CString::operator != (const CString &String) const
{
	return !(*this == String);
}

// ----------------------------------------------------------------
// Name:		~CString
// Description: None
// ----------------------------------------------------------------
bool CString::operator < (const CString &s) const
{
	if (GetLength() < s.GetLength())
		return true;

	return StringCompare(GetPointer(), s.GetPointer()) < 0;
}

// ----------------------------------------------------------------
// Name:		operator +
// Description: None
// ----------------------------------------------------------------
CString CString::operator + (char Char) const
{
	CString Copy = *this;

	Copy.m_Array.RemoveLast();
	Copy.m_Array.InsertLast(Char);
	Copy.m_Array.InsertLast(0);

	return Copy;
}

// ----------------------------------------------------------------
// Name:		operator +
// Description: None
// ----------------------------------------------------------------
CString CString::operator + (const CString &String) const
{
	CString Copy = *this;

	Copy.m_Array.RemoveLast();
	Copy.m_Array.InsertLast(String.GetPointer(), String.GetLength());
	Copy.m_Array.InsertLast(0);

	return Copy;
}

// ----------------------------------------------------------------
// Name:		operator +=
// Description: None
// ----------------------------------------------------------------
void CString::operator += (char Char)
{
	m_Array.RemoveLast(); // Remove traling zero
	m_Array.InsertLast(Char);
	m_Array.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		operator +=
// Description: None
// ----------------------------------------------------------------
void CString::operator += (const CString &String)
{
	m_Array.RemoveLast(); // Remove traling zero
	m_Array.InsertLast(String.GetPointer(), String.GetLength());
	m_Array.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		operator []
// Description: None
// ----------------------------------------------------------------
char& CString::operator [] (int i)
{
	Assert(i >= 0 && i < GetLength());

	return m_Array[i];
}

// ----------------------------------------------------------------
// Name:		operator []
// Description: None
// ----------------------------------------------------------------
char CString::operator [] (int i) const
{
	Assert(i >= 0 && i < GetLength());

	return m_Array[i];
}

// ----------------------------------------------------------------
// Name:		BeginsWith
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
// Name:		InsertAt
// Description: None
// ----------------------------------------------------------------
void NFramework::CString::InsertAt(int Index, int Char)
{
	m_Array.InsertAt(Index, Char);
}

// ----------------------------------------------------------------
// Name:		RemoveAt
// Description: None
// ----------------------------------------------------------------
void CString::RemoveAt(int i)
{
	Assert(i >= 0 && i < GetLength());

	m_Array.RemoveAt(i);
}

// ----------------------------------------------------------------
// Name:		RemoveLast
// Description: None
// ----------------------------------------------------------------
void CString::RemoveLast()
{
	if (GetLength() > 0)
	{
		m_Array.RemoveLast();
		m_Array.RemoveLast();
		m_Array.InsertLast(0);
	}
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CString::Clear()
{
	m_Array.Clear();
	m_Array.InsertLast(0);
}

// ----------------------------------------------------------------
// Name:		SetLength
// Description: None
// ----------------------------------------------------------------
void CString::SetLength(int Size)
{
	m_Array.RemoveLast();
	m_Array.SetSize(Size);
	m_Array.InsertLast(0);
}

// ----------------------------------------------------------------
// Name:		IsEmpty
// Description: None
// ----------------------------------------------------------------
bool CString::IsEmpty() const
{
	return GetLength() == 0;
}

// ----------------------------------------------------------------
// Name:		IsValidIndex
// Description: None
// ----------------------------------------------------------------
bool NFramework::CString::IsValidIndex(int Index) const
{
	return Index >= 0 && Index < GetLength();
}

// ----------------------------------------------------------------
// Name:		Format
// Description: None
// ----------------------------------------------------------------
const CString& CString::Format(const char *pFormat,...)
{
	Clear();

	//
	char aBuffer[1024];

	StringFormatPtr(aBuffer, 1024, &pFormat);

	m_Array.RemoveLast();
	m_Array.InsertLast(aBuffer, StringLength(aBuffer));
	m_Array.InsertLast(0);

	return *this;
}

// ----------------------------------------------------------------
// Name:		Trim
// Description: None
// ----------------------------------------------------------------
void CString::Trim()
{
	while (GetLength() > 0 && (GetFirst() == ' ' || GetFirst() == '\t'))
		RemoveAt(0);

	while (GetLength() > 0 && (GetLast() == ' ' || GetLast() == '\t'))
		RemoveLast();
}

// ----------------------------------------------------------------
// Name:		Find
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
// Name:		FindReverse
// Description: None
// ----------------------------------------------------------------
int CString::FindReverse(char Char, int Start) const
{
	if (Start == -1)
		Start = GetLength() - 1;

	if (IsValidIndex(Start))
	{
		for (int i = Start; i >= 0; i--)
			if (m_Array[i] == Char)
				return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Name:		Find
// Description: None
// ----------------------------------------------------------------
int CString::Find(const CString &String, int Start) const
{
	for (int i = Start; i <= GetLength() - String.GetLength(); i++)
	{
		bool Found = true;

		for (int j = 0; j < String.GetLength(); j++)
			if (m_Array[i + j] != String[j])
			{
				Found = false;
				break;
			}

		if (Found)
			return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Name:		Replace
// Description: None
// ----------------------------------------------------------------
bool CString::Replace(const CString &Replace, const CString &With)
{
	bool Replaced = false;

	for (;;)
	{
		int Pos = Find(Replace);

		if (Pos == -1)
			return Replaced;

		m_Array.RemoveLast();

		for (int i = 0; i < Replace.GetLength(); i++)
			m_Array.RemoveAt(Pos);

		for (int i = 0; i < With.GetLength(); i++)
			m_Array.InsertAt(Pos++, With[i]);

		m_Array.InsertLast(0);

		Replaced = true;
	}

	return Replaced;
}

// ----------------------------------------------------------------
// Name:		RemoveAll
// Description: None
// ----------------------------------------------------------------
void CString::RemoveAll(char Char)
{
	for (int i = 0; i < GetLength(); i++)
		if (m_Array[i] == Char)
			m_Array.RemoveAt(i--);
}

// ----------------------------------------------------------------
// Name:		GetInt
// Description: None
// ----------------------------------------------------------------
int CString::GetInt() const
{
	if (m_Array.IsEmpty())
		return 0; // Hmm

	return StringGetInt(GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetFloat
// Description: None
// ----------------------------------------------------------------
fp32 CString::GetFloat() const
{
	if (m_Array.IsEmpty())
		return 0.0f; // Hmm

	return StringGetFloat(GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetBool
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
// Name:		GetLowerCase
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
// Name:		GetUpperCase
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
// Name:		GetSubString
// Description: None
// ----------------------------------------------------------------
CString CString::GetSubString(int Pos, int Len) const
{
	CString SubString;

	for (int i = Pos; i < Pos + Len; i++)
	{
		if (i >= GetLength())
			break;

		SubString += m_Array[i];
	}

	return SubString;
}

// ----------------------------------------------------------------
// Name:		Split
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

		rSubStrings.InsertLast(SubString);
	}
}

// ----------------------------------------------------------------
// Name:		GetFirstSubString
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
// Name:		GetLastSubString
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
