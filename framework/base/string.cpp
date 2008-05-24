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

//
void CString::operator = (const CString &String)
{
	m_Data = String.m_Data;
}

bool CString::operator == (const char *s) const
{
	return StringCompare(GetPointer(), s) == 0;
}

//
bool CString::operator == (const CString &s) const
{
	if (GetLength() != s.GetLength())
		return false;

	return StringCompare(GetPointer(), s.GetPointer()) == 0;
}

//
bool CString::operator != (const CString &String) const
{
	return !(*this == String);
}

bool CString::operator < (const CString &s) const
{
	if (GetLength() < s.GetLength())
		return true;

	return StringCompare(GetPointer(), s.GetPointer()) < 0;
}

//
CString CString::operator + (char _Char) const
{
	CString Copy = *this;

	Copy.m_Data.EraseLast();
	Copy.m_Data.InsertLast(_Char);
	Copy.m_Data.InsertLast(0);

	return Copy;
}

//
CString CString::operator + (const CString &String) const
{
	CString Copy = *this;

	Copy.m_Data.EraseLast();
	Copy.m_Data.InsertLast(String.GetPointer(), String.GetLength());
	Copy.m_Data.InsertLast(0);

	return Copy;
}

//
void CString::operator += (char Char)
{
	m_Data.EraseLast(); // Remove traling zero
	m_Data.InsertLast(Char);
	m_Data.InsertLast(0); // Insert trailing zero
}

//
void CString::operator += (const CString &String)
{
	m_Data.EraseLast(); // Remove traling zero
	m_Data.InsertLast(String.GetPointer(), String.GetLength());
	m_Data.InsertLast(0); // Insert trailing zero
}

//
char& CString::operator [] (int i)
{
	Assert(i >= 0 && i < GetLength());

	return m_Data[i];
}

//
char CString::operator [] (int i) const
{
	Assert(i >= 0 && i < GetLength());

	return m_Data[i];
}

//
bool CString::BeginsWith(const CString &String) const
{
	if (String.GetLength() > GetLength())
		return false;

	for (int i = 0; i < String.GetLength(); i++)
		if (m_Data[i] != String[i])
			return false;

	return true;
}

//
void CString::EraseByIndex(int i)
{
	Assert(i >= 0 && i < GetLength());

	m_Data.EraseByIndex(i);
}

//
void CString::EraseLast()
{
	if (GetLength() > 0)
		m_Data.EraseByIndex(GetLength() - 1);
}

//
void CString::Clear()
{
	m_Data.Clear();
	m_Data.InsertLast(0);
}

//
void CString::SetLength(int Size)
{
	m_Data.EraseLast();
	m_Data.SetLength(Size);
	m_Data.InsertLast(0);
}

//
bool CString::IsEmpty() const
{
	return GetLength() == 0;
}

//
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

//
void CString::Trim()
{
	while (GetLength() && (GetFirst() == ' ' || GetFirst() == '\t'))
		EraseByIndex(0);

	while (GetLength() && (GetLast() == ' ' || GetLast() == '\t'))
		EraseLast();
}

int CString::Find(char Char) const
{
	for (int i = 0; i < GetLength(); i++)
		if (m_Data[i] == Char)
			return i;

	return -1;
}

//
int CString::FindFromEnd(char Char) const
{
	for (int i = GetLength() - 1; i >= 0; i--)
		if (m_Data[i] == Char)
			return i;

	return -1;
}

//
int CString::Find(const CString &String) const
{
	for (int i = 0; i <= GetLength() - String.GetLength(); i++)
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

//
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
			m_Data.EraseByIndex(Pos);

		for (int i = 0; i < With.GetLength(); i++)
			m_Data.InsertByIndex(Pos++, With[i]);

		m_Data.InsertLast(0);

		Replaced = true;
	}

	return Replaced;
}

//
void CString::RemoveAll(char Char)
{
	for (int i = 0; i < GetLength(); i++)
		if (m_Data[i] == Char)
			m_Data.EraseByIndex(i--);
}

//
int CString::GetInt() const
{
	if (m_Data.IsEmpty())
		return 0; // Hmm

	return StringGetInt(GetPointer());
}

//
fp32 CString::GetFloat() const
{
	if (m_Data.IsEmpty())
		return 0.0f; // Hmm

	return StringGetFloat(GetPointer());
}

//
bool CString::GetBool() const
{
	if (*this == "true")
		return true;
	else if (*this == "false")
		return false;
	else
        return GetInt() != 0;
}

//
CString CString::GetLowerCase() const
{
	CString String = *this;

	for (int i = 0; i < GetLength(); i++)
		if (String[i] >= 'A' && String[i] <= 'Z')
			String[i] += 'a' - 'A';

	return String;
}

//
CString CString::GetUpperCase() const
{
	CString String = *this;

	for (int i = 0; i < GetLength(); i++)
		if (String[i] >= 'a' && String[i] <= 'z')
			String[i] -= 'a' - 'A';

	return String;
}

//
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

//
void CString::Explode(TArray<CString> &rSubStrings, char Seperator) const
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

//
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

//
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

//
uint32 CString::BitStringToNumber() const
{
	uint32 Value = 0;

	for (int i = 0; i < GetLength(); i++)
	{
		Value <<= 1;

		if (m_Data[i] == '1')
			Value |= 1;
	}

	return Value;
}

//
CString CString::BitStringToByteString() const
{
	//	=> 010101010101
	//	<= 01010101 01010000

	CString ByteString;

	int CurrentByte = 0;
	int CurrentBit	= -1;

	ByteString += 0;

	for (int i = 0; i < GetLength(); i++)
	{
		if (++CurrentBit > 7)
		{
			CurrentByte++;
			CurrentBit = 0;

			ByteString += (char)0;
		}

		if (m_Data[i] == '1')
			SetBit(ByteString[CurrentByte], CurrentBit);
		else
			ClearBit(ByteString[CurrentByte], CurrentBit);
	}

	return ByteString;
}

//
CString CString::ByteStringToBitString(int32 Bits) const
{
	//	=> 01010101 0101000
	//	<= 010101010101

	CString BitString;
	int CurrentBit = 0;

	for (int i = 0; i < GetLength(); i++)
		for (int iBit = 0; iBit < 8; iBit++)
		{
			BitString += IsBitSet(m_Data[i], iBit) ? '1' : '0';

			if (++CurrentBit >= Bits)
				return BitString;
		}

	return BitString;
}
