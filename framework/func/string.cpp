// ----------------------------------------------------------------
// File: string.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <framework/base/memory.h>
#include "string.h"

using namespace NFramework;

//
CString::CString()
{
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
CString::CString(const CString &String)
{
	m_Vector = String.m_Vector;
}

//
CString::CString(const int8 *String)
{
	m_Vector.InsertLast(String,NFoo::StringLength(String));
	m_Vector.InsertLast(0); // Insert trailing zero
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
	if (Length() != String.Length())
		return false;

	for (int i = 0; i < Length(); i++)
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
CString CString::operator + (int8 _Char) const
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
	Copy.m_Vector.InsertLast(String.CStr(), String.Length());
	Copy.m_Vector.InsertLast(0);

	return Copy;
}

//
void CString::operator += (int8 Char)
{
	m_Vector.EraseLast(); // Remove traling zero
	m_Vector.InsertLast(Char);
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
void CString::operator += (const CString &String)
{
	m_Vector.EraseLast(); // Remove traling zero
	m_Vector.InsertLast(String.CStr(), String.Length());
	m_Vector.InsertLast(0); // Insert trailing zero
}

//
int8& CString::operator [] (int i)
{
#ifdef FOO_MODE_DEBUG
	Assert(i >= 0 && i < Length());
#endif

	return m_Vector[i];
}

//
int8 CString::operator [] (int i) const
{
#ifdef FOO_MODE_DEBUG
	Assert(i >= 0 && i < Length());
#endif

	return m_Vector[i];
}

//
const int8 *CString::CStr() const
{
	return LinearAddress();
}
//
bool CString::BeginsWith(const CString &String) const
{
	if (String.Length() > Length())
		return false;

	for (int i = 0; i < String.Length(); i++)
		if (m_Vector[i] != String[i])
			return false;

	return true;
}

//
void CString::EraseByIndex(int i)
{
#ifdef FOO_MODE_DEBUG
	Assert(i >= 0 && i < Length());
#endif

	m_Vector.EraseByIndex(i);
}

//
void CString::EraseLast()
{
	if (Length() > 0)
		m_Vector.EraseByIndex(Length() - 1);
}

//
void CString::Clear()
{
	m_Vector.Clear();
	m_Vector.InsertLast(0);
}

//
void CString::SetLength(int _Size)
{
	m_Vector.EraseLast();
	m_Vector.SetLength(_Size);
	m_Vector.InsertLast(0);
}

//
int CString::Length() const
{
	return m_Vector.Length() - 1;
}

//
bool CString::Empty() const
{
	return Length() == 0;
}

//
const CString& CString::Format(const int8 *pFormat,...)
{
	Clear();

	//
	int8 aBuffer[1024];

	NFoo::StringCFormatArgList(aBuffer, &pFormat);

	m_Vector.EraseLast();
	m_Vector.InsertLast(aBuffer, NFoo::StringLength(aBuffer));
	m_Vector.InsertLast(0);

	return *this;
}

//
void CString::Trim()
{
	while (Length() && (First() == ' ' || First() == '\t'))
		EraseByIndex(0);

	while (Length() && (Last() == ' ' || Last() == '\t'))
		EraseLast();
}

//
bool CString::HasFileExt() const
{
	return FindFromEnd('.') != -1;
}

//
void CString::RemoveFileExt()
{
	int Pos = FindFromEnd('.');

	if (Pos == -1)
		return;

	while (Length() > Pos)
		EraseLast();
}

//
void CString::RemoveFilePath()
{
	int Pos = FindFromEnd('/');

	if (Pos != -1)
		*this = CString(CStr() + Pos + 1);

	Pos = FindFromEnd('\\');

	if (Pos != -1)
		*this = CString(CStr() + Pos + 1);
}

//
int CString::Find(int8 Char) const
{
	for (int i = 0; i < Length(); i++)
		if (m_Vector[i] == Char)
			return i;

	return -1;
}

//
int CString::FindFromEnd(int8 Char) const
{
	for (int i = Length() - 1; i >= 0; i--)
		if (m_Vector[i] == Char)
			return i;

	return -1;
}

//
int CString::Find(const CString &String) const
{
	for (int i = 0; i <= Length() - String.Length(); i++)
	{
		bool Found = true;

		for (int j = 0; j < String.Length(); j++)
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

	for (int i = 0; i < Replace.Length(); i++)
		m_Vector.EraseByIndex(Pos);

	for (int i = 0; i < With.Length(); i++)
		m_Vector.InsertByIndex(Pos++, With[i]);

	m_Vector.InsertLast(0);

	return true;
}

//
void CString::RemoveAll(int8 Char)
{
	for (int i = 0; i < Length(); i++)
		if (m_Vector[i] == Char)
			m_Vector.EraseByIndex(i--);
}

//
int CString::ToInt() const
{
	if (m_Vector.Empty())
		return 0; // Hmm

	return NFoo::StringGetInt(CStr());
}

//
fp32 CString::ToFloat() const
{
	if (m_Vector.Empty())
		return 0.0f; // Hmm

	return NFoo::StringGetFloat(CStr());
}

//
bool CString::ToBool() const
{
	if (*this == "true")
		return true;
	else if (*this == "false")
		return false;
	else
        return ToInt() != 0;
}

//
CString CString::ToLower() const
{
	CString String = *this;

	for (int i = 0; i < Length(); i++)
		if (String[i] >= 'A' && String[i] <= 'Z')
			String[i] += 'a' - 'A';

	return String;
}

//
CString CString::ToUpper() const
{
	CString String = *this;

	for (int i = 0; i < Length(); i++)
		if (String[i] >= 'a' && String[i] <= 'z')
			String[i] -= 'a' - 'A';

	return String;
}

//
CString CString::SubString(int Pos, int Len) const
{
	CString SubString;

	for (int i = Pos; i < Pos + Len; i++)
	{
		if (i >= Length())
			break;

		SubString += m_Vector[i];
	}

	return SubString;
}

//
void CString::Explode(TVector<CString> &rSubStrings, int8 Seperator) const
{
	int Index = 0;			

	while (Index < Length())
	{
		while (m_Vector[Index] == Seperator)
			if (++Index >= Length())
				return;

		CString SubString;

		while (Index < Length() && m_Vector[Index] != Seperator)
			SubString += m_Vector[Index++];

		rSubStrings.InsertLast(SubString);
	}
}

//
CString CString::GetFirstSubString(int8 Seperator) const
{
	CString SubString;
	int Index = 0;			

	while (m_Vector[Index] == Seperator)
		if (++Index >= Length())
			return SubString;

	while (Index < Length() && m_Vector[Index] != Seperator)
		SubString += m_Vector[Index++];

	return SubString;
}

//
CString CString::GetLastSubString(int8 Seperator) const
{
	CString SubString;
	int Index = 0;			

	while (Index < Length())
	{
		SubString = "";

		while (m_Vector[Index] == Seperator)
			if (++Index >= Length())
				return SubString;

		while (Index < Length() && m_Vector[Index] != Seperator)
			SubString += m_Vector[Index++];
	}

	return SubString;
}

//
uint32 CString::BitStringToNumber() const
{
	uint32 Value = 0;

	for (int i = 0; i < Length(); i++)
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

	for (int i = 0; i < Length(); i++)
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

	for (int i = 0; i < Length(); i++)
		for (int iBit = 0; iBit < 8; iBit++)
		{
			BitString += BitSet(m_Vector[i], iBit) ? '1' : '0';

			if (++CurrentBit >= Bits)
				return BitString;
		}

	return BitString;
}
