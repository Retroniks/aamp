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
	m_Data.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
CString::CString(const char *pString)
{
	m_Data.InsertLast(pString, StringLength(pString));
	m_Data.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
CString::CString(const CString &String)
{
	m_Data = String.m_Data;
}

// ----------------------------------------------------------------
// Name:		CString
// Description: None
// ----------------------------------------------------------------
NFramework::CString::CString(const CStaticString &String)
{
	m_Data.InsertLast(String.GetPointer(), String.GetLength());
	m_Data.InsertLast(0); // Insert trailing zero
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
	m_Data = String.m_Data;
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

	Copy.m_Data.EraseLast();
	Copy.m_Data.InsertLast(Char);
	Copy.m_Data.InsertLast(0);

	return Copy;
}

// ----------------------------------------------------------------
// Name:		operator +
// Description: None
// ----------------------------------------------------------------
CString CString::operator + (const CString &String) const
{
	CString Copy = *this;

	Copy.m_Data.EraseLast();
	Copy.m_Data.InsertLast(String.GetPointer(), String.GetLength());
	Copy.m_Data.InsertLast(0);

	return Copy;
}

// ----------------------------------------------------------------
// Name:		operator +=
// Description: None
// ----------------------------------------------------------------
void CString::operator += (char Char)
{
	m_Data.EraseLast(); // Remove traling zero
	m_Data.InsertLast(Char);
	m_Data.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		operator +=
// Description: None
// ----------------------------------------------------------------
void CString::operator += (const CString &String)
{
	m_Data.EraseLast(); // Remove traling zero
	m_Data.InsertLast(String.GetPointer(), String.GetLength());
	m_Data.InsertLast(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Name:		operator []
// Description: None
// ----------------------------------------------------------------
char& CString::operator [] (int i)
{
	Assert(i >= 0 && i < GetLength());

	return m_Data[i];
}

// ----------------------------------------------------------------
// Name:		operator []
// Description: None
// ----------------------------------------------------------------
char CString::operator [] (int i) const
{
	Assert(i >= 0 && i < GetLength());

	return m_Data[i];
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
		if (m_Data[i] != String[i])
			return false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Erase
// Description: None
// ----------------------------------------------------------------
void CString::Erase(int i)
{
	Assert(i >= 0 && i < GetLength());

	m_Data.Erase(i);
}

// ----------------------------------------------------------------
// Name:		EraseLast
// Description: None
// ----------------------------------------------------------------
void CString::EraseLast()
{
	if (GetLength() > 0)
	{
		m_Data.EraseLast();
		m_Data.EraseLast();
		m_Data.InsertLast(0);
	}
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CString::Clear()
{
	m_Data.Clear();
	m_Data.InsertLast(0);
}

// ----------------------------------------------------------------
// Name:		SetLength
// Description: None
// ----------------------------------------------------------------
void CString::SetLength(int Size)
{
	m_Data.EraseLast();
	m_Data.SetSize(Size);
	m_Data.InsertLast(0);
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

	m_Data.EraseLast();
	m_Data.InsertLast(aBuffer, StringLength(aBuffer));
	m_Data.InsertLast(0);

	return *this;
}

// ----------------------------------------------------------------
// Name:		Trim
// Description: None
// ----------------------------------------------------------------
void CString::Trim()
{
	while (GetLength() > 0 && (GetFirst() == ' ' || GetFirst() == '\t'))
		Erase(0);

	while (GetLength() > 0 && (GetLast() == ' ' || GetLast() == '\t'))
		EraseLast();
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
			if (m_Data[i] == Char)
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
			if (m_Data[i] == Char)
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
			if (m_Data[i + j] != String[j])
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

		m_Data.EraseLast();

		for (int i = 0; i < Replace.GetLength(); i++)
			m_Data.Erase(Pos);

		for (int i = 0; i < With.GetLength(); i++)
			m_Data.Insert(Pos++, With[i]);

		m_Data.InsertLast(0);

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
		if (m_Data[i] == Char)
			m_Data.Erase(i--);
}

// ----------------------------------------------------------------
// Name:		GetInt
// Description: None
// ----------------------------------------------------------------
int CString::GetInt() const
{
	if (m_Data.IsEmpty())
		return 0; // Hmm

	return StringGetInt(GetPointer());
}

// ----------------------------------------------------------------
// Name:		GetFloat
// Description: None
// ----------------------------------------------------------------
fp32 CString::GetFloat() const
{
	if (m_Data.IsEmpty())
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

		SubString += m_Data[i];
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
		while (m_Data[Index] == Seperator)
			if (++Index >= GetLength())
				return;

		CString SubString;

		while (Index < GetLength() && m_Data[Index] != Seperator)
			SubString += m_Data[Index++];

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

	while (m_Data[Index] == Seperator)
		if (++Index >= GetLength())
			return SubString;

	while (Index < GetLength() && m_Data[Index] != Seperator)
		SubString += m_Data[Index++];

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

		while (m_Data[Index] == Seperator)
			if (++Index >= GetLength())
				return SubString;

		while (Index < GetLength() && m_Data[Index] != Seperator)
			SubString += m_Data[Index++];
	}

	return SubString;
}
