// ----------------------------------------------------------------
// File: string.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "libc.h"
#include "memory.h"
#include "string.h"

using namespace NFramework;

//
CString::CString()
{
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
CString::CString(const char *pString)
{
	m_Vector.InsertLast(pString, StringLength(pString));
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
CString::CString(const CString &String)
{
	m_Vector = String.m_Vector;
}

//
CString::~CString()
{
}

//
void CString::operator = (const CString &String)
{
	m_Vector = String.m_Vector;
}

//
bool CString::operator == (const CString &String) const
{
	if (GetLength() != String.GetLength())
		return false;

	for (int i = 0; i < GetLength(); i++)
		if (m_Vector[i] != String[i])
			return false;

	return true;
}

//
bool CString::operator != (const CString &String) const
{
	return !(*this == String);
}

//
CString CString::operator + (char _Char) const
{
	CString Copy = *this;

	Copy.m_Vector.EraseLast();
	Copy.m_Vector.InsertLast(_Char);
	Copy.m_Vector.InsertLast(0);

	return Copy;
}

//
CString CString::operator + (const CString &String) const
{
	CString Copy = *this;

	Copy.m_Vector.EraseLast();
	Copy.m_Vector.InsertLast(String.GetPointer(), String.GetLength());
	Copy.m_Vector.InsertLast(0);

	return Copy;
}

//
void CString::operator += (char Char)
{
	m_Vector.EraseLast(); // Remove traling zero
	m_Vector.InsertLast(Char);
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
void CString::operator += (const CString &String)
{
	m_Vector.EraseLast(); // Remove traling zero
	m_Vector.InsertLast(String.GetPointer(), String.GetLength());
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
char& CString::operator [] (int i)
{
	Assert(i >= 0 && i < GetLength());

	return m_Vector[i];
}

//
char CString::operator [] (int i) const
{
	Assert(i >= 0 && i < GetLength());

	return m_Vector[i];
}

//
bool CString::BeginsWith(const CString &String) const
{
	if (String.GetLength() > GetLength())
		return false;

	for (int i = 0; i < String.GetLength(); i++)
		if (m_Vector[i] != String[i])
			return false;

	return true;
}

//
void CString::EraseByIndex(int i)
{
	Assert(i >= 0 && i < GetLength());

	m_Vector.EraseByIndex(i);
}

//
void CString::EraseLast()
{
	if (GetLength() > 0)
		m_Vector.EraseByIndex(GetLength() - 1);
}

//
void CString::Clear()
{
	m_Vector.Clear();
	m_Vector.InsertLast(0);
}

//
void CString::SetLength(int Size)
{
	m_Vector.EraseLast();
	m_Vector.SetLength(Size);
	m_Vector.InsertLast(0);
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

	StringFormatArgList(aBuffer, &pFormat);

	m_Vector.EraseLast();
	m_Vector.InsertLast(aBuffer, StringLength(aBuffer));
	m_Vector.InsertLast(0);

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

//
bool CString::HasFileExt() const
{
	return FindFromEnd('.') > FindFromEnd('/');
}

//
CString CString::GetFileExt() const
{
	int Pos = FindFromEnd('.');

	if (Pos == -1)
		return "";

	return CString(GetPointer() + Pos);
}

//
CString CString::GetFilePath() const
{
	int Pos = FindFromEnd('/');

	if (Pos == -1)
		return "";

	return GetSubString(0, Pos+1);
}

//
void CString::RemoveFileExt()
{
	int Pos = FindFromEnd('.');

	if (Pos == -1)
		return;

	while (GetLength() > Pos)
		EraseLast();
}

//
void CString::RemoveFilePath()
{
	// /
	int Pos = FindFromEnd('/');

	if (Pos != -1)
		*this = CString(GetPointer() + Pos + 1);

	// \ 
	Pos = FindFromEnd('\\');

	if (Pos != -1)
		*this = CString(GetPointer() + Pos + 1);
}

//
int CString::Find(char Char) const
{
	for (int i = 0; i < GetLength(); i++)
		if (m_Vector[i] == Char)
			return i;

	return -1;
}

//
int CString::FindFromEnd(char Char) const
{
	for (int i = GetLength() - 1; i >= 0; i--)
		if (m_Vector[i] == Char)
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
			if (m_Vector[i + j] != String[j])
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
	int Pos = Find(Replace);

	if (Pos == -1)
		return false;

	m_Vector.EraseLast();

	for (int i = 0; i < Replace.GetLength(); i++)
		m_Vector.EraseByIndex(Pos);

	for (int i = 0; i < With.GetLength(); i++)
		m_Vector.InsertByIndex(Pos++, With[i]);

	m_Vector.InsertLast(0);

	return true;
}

//
void CString::RemoveAll(char Char)
{
	for (int i = 0; i < GetLength(); i++)
		if (m_Vector[i] == Char)
			m_Vector.EraseByIndex(i--);
}

//
int CString::GetInt() const
{
	if (m_Vector.IsEmpty())
		return 0; // Hmm

	return StringGetInt(GetPointer());
}

//
fp32 CString::GetFloat() const
{
	if (m_Vector.IsEmpty())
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

		SubString += m_Vector[i];
	}

	return SubString;
}

//
void CString::Explode(TVector<CString> &rSubStrings, char Seperator) const
{
	int Index = 0;			

	while (Index < GetLength())
	{
		while (m_Vector[Index] == Seperator)
			if (++Index >= GetLength())
				return;

		CString SubString;

		while (Index < GetLength() && m_Vector[Index] != Seperator)
			SubString += m_Vector[Index++];

		rSubStrings.InsertLast(SubString);
	}
}

//
CString CString::GetFirstSubString(char Seperator) const
{
	CString SubString;
	int Index = 0;			

	while (m_Vector[Index] == Seperator)
		if (++Index >= GetLength())
			return SubString;

	while (Index < GetLength() && m_Vector[Index] != Seperator)
		SubString += m_Vector[Index++];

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

		while (m_Vector[Index] == Seperator)
			if (++Index >= GetLength())
				return SubString;

		while (Index < GetLength() && m_Vector[Index] != Seperator)
			SubString += m_Vector[Index++];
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

		if (m_Vector[i] == '1')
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

		if (m_Vector[i] == '1')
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
			BitString += IsBitSet(m_Vector[i], iBit) ? '1' : '0';

			if (++CurrentBit >= Bits)
				return BitString;
		}

	return BitString;
}
