// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: string.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/base/io/stream.h>
#include "string.h"

FStaticString::FStaticString()
{
	m_pString = 0x0;
}

FStaticString::FStaticString(const char* pString)
{
	m_pString = pString;
	F_ASSERT(m_pString != 0x0);
}

FStaticString::FStaticString(const FStaticString& String)
{
	m_pString = String.GetPtr();
	F_ASSERT(m_pString != 0x0);
}

void FStaticString::operator = (const char* pString)
{
	m_pString = pString;
	F_ASSERT(m_pString != 0x0);
}

void FStaticString::operator = (const FStaticString& String)
{
	m_pString = String.m_pString;
}

bool FStaticString::operator == (const FStaticString& String) const
{
	F_ASSERT(m_pString != 0x0);
	return FStrCompare(m_pString, String.m_pString) == 0;
}

bool FStaticString::operator != (const FStaticString& String) const
{
	F_ASSERT(m_pString != 0x0);
	return FStrCompare(m_pString, String.m_pString) != 0;
}

char FStaticString::operator [] (int i) const
{
	F_ASSERT(m_pString != 0x0);
	F_ASSERT(i >= 0 && i < GetLength());

	return m_pString[i];
}

int FStaticString::GetInt() const
{
	F_ASSERT(m_pString != 0x0);
	return FStrToInt(m_pString);
}

fp32 FStaticString::GetFloat() const
{
	F_ASSERT(m_pString != 0x0);
	return FStrToFloat(m_pString);
}

bool FStaticString::GetBool() const
{
	F_ASSERT(m_pString != 0x0);
	if (*this == "true")
		return true;
	else if (*this == "false")
		return false;
	else
		return GetInt() != 0;
}

int FStaticString::GetLength() const
{
	F_ASSERT(m_pString != 0x0);
	return FStrLength(m_pString);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString::FString() : m_Array(true)
{
	m_Array.PushBack(0); // Insert trailing zero
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString::FString(const char* pString) : m_Array(true)
{
	m_Array.Append(pString, FStrLength(pString)+1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString::FString(const FString& String) : m_Array(String.m_Array, true)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString::FString(const FStaticString& String) : m_Array(true)
{
	m_Array.Append(String.GetPtr(), String.GetLength()+1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString::~FString()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator =
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::operator = (const FString& String)
{
	m_Array = String.m_Array;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator ==
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::operator == (const char* s) const
{
	return FStrCompare(GetPtr(), s) == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator ==
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::operator == (const FString& s) const
{
	if (GetLength() != s.GetLength())
		return false;

	return FStrCompare(GetPtr(), s.GetPtr()) == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator !=
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::operator != (const FString& String) const
{
	return !(*this == String);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator <
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::operator < (const FString& s) const
{
	return FStrCompare(GetPtr(), s.GetPtr()) < 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator >
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::operator > (const FString& s) const
{
	return FStrCompare(GetPtr(), s.GetPtr()) > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator +
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FString::operator + (char Char) const
{
	FString Copy = *this;

	Copy.m_Array.PopBack();
	Copy.m_Array.PushBack(Char);
	Copy.m_Array.PushBack(0);

	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator +
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FString::operator + (const FString& String) const
{
	FString Copy = *this;

	Copy.m_Array.PopBack();
	Copy.m_Array.Append(String.m_Array);

	return Copy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator +=
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::operator += (char Char)
{
	m_Array.GetLast() = Char; // Replace traling zero
	m_Array.PushBack(0); // Insert trailing zero
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator +=
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::operator += (const FString& String)
{
	m_Array.PopBack(); // Remove traling zero
	m_Array.Append(String.m_Array);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BeginsWith
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::BeginsWith(const FString& Substring) const
{
	int SubLength = Substring.GetLength();
	if (SubLength == 0)
		return true;

	int Length = GetLength();
	if (SubLength > Length)
		return false;

	const char* pString = m_Array.GetPtr();

	for (int i = 0; i < SubLength; i++)
		if (pString[i] != Substring[i])
			return false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BeginsWith
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::EndsWith(const FString& Substring) const
{
	int SubLength = Substring.GetLength();
	if (SubLength == 0)
		return true;

	int Length = GetLength();
	if (SubLength > Length)
		return false;

	const char* pString = &m_Array[Length - SubLength];

	for (int i = 0; i < SubLength; i++)
		if (pString[i] != Substring[i])
			return false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InsertAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::InsertAt(int Index, int Char)
{
	m_Array.InsertAt(Index, Char);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InsertAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::InsertAt(int Index, const FString& Text)
{
	int Len = Text.GetLength();
	
	for (int i = 0; i < Len; i++)
		m_Array.InsertAt(Index + i, Text[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::RemoveAt(int i)
{
	F_ASSERT(i >= 0 && i < GetLength());

	m_Array.RemoveAt(i);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PopBack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::PopBack()
{
	if (GetLength() > 0)
	{
		int ArrayLen = m_Array.GetLength();
		m_Array[ArrayLen-2] = m_Array[ArrayLen-1];
		m_Array.PopBack();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::Clear()
{
	m_Array.Clear();
	m_Array.PushBack(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetLength
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::SetLength(int Length)
{
	m_Array.PopBack();
	m_Array.SetLength(Length);
	m_Array.PushBack(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsEmpty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::IsEmpty() const
{
	return GetLength() == 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsNotEmpty
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::IsNotEmpty() const
{
	return GetLength() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsValidIndex
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::IsValidIndex(int Index) const
{
	return Index >= 0 && Index < GetLength();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reserve
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::Reserve(int Length)
{
	m_Array.Reserve(Length);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ToLowerCase
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::ToLowerCase()
{
	for (int i = m_Array.GetLength(); i--;)
		m_Array[i] = FToLower(m_Array[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ToUpperCase
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::ToUpperCase()
{
	for (int i = m_Array.GetLength(); i--;)
		m_Array[i] = FToUpper(m_Array[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Format
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FString& FString::Format(const char* pFormat,...)
{
	char pBuffer[1024];

	va_list ArgList;
	va_start(ArgList, pFormat);
	FStrFormatArgList(pBuffer, 1024, pFormat, ArgList);
	va_end(ArgList);

	m_Array.Clear();
	m_Array.Append(pBuffer, FStrLength(pBuffer)+1);

	return *this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Parse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::Parse(const char* pFormat, ...) const
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	FStrParseArgList(GetPtr(), pFormat, ArgList);
	va_end(ArgList);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Trim
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::Trim()
{
	while (GetLength() > 0 && (GetLast() == ' ' || GetLast() == '\t'))
		PopBack();

	while (GetLength() > 0 && (GetFirst() == ' ' || GetFirst() == '\t'))
		RemoveAt(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Find
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FString::Find(char Char, int Start) const
{
	if (IsValidIndex(Start))
	{
		for (int i = Start; i < GetLength(); i++)
			if (m_Array[i] == Char)
				return i;
	}

	return -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindReverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FString::FindReverse(char Char, int Start) const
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Find
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FString::Find(const FString& String, int Start) const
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Replace
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::Replace(const FString& Replace, const FString& With)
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveAll
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::RemoveAll(char Char)
{
	for (int i = GetLength(); i--;)
		if (m_Array[i] == Char)
			m_Array.RemoveAt(i);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseInt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FString::ParseInt() const
{
	if (m_Array.IsEmpty())
		return 0; // Hmm

	return FStrToInt(GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseFloat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FString::ParseFloat() const
{
	if (m_Array.IsEmpty())
		return 0.0f; // Hmm

	return FStrToFloat(GetPtr());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ParseBool
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::ParseBool() const
{
	FString Lowered = GetLowerCase();
	Lowered.Trim();
	if (Lowered == "true")
		return true;
	else if (Lowered == "false")
		return false;
	else
		return ParseInt() != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLowerCase
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FString::GetLowerCase() const
{
	FString String = *this;
	String.ToLowerCase();
	return String;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetUpperCase
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FString::GetUpperCase() const
{
	FString String = *this;
	String.ToUpperCase();
	return String;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSubString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FString::GetSubString(int iStart, int iEnd) const
{
	FString SubString;

	int Length = GetLength();

	if (iEnd < 0 || iEnd > Length)
		iEnd = Length;

	for (int i = iStart; i < iEnd; i++)
		SubString += m_Array[i];

	return SubString;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetSubStringBySeparator
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FString::GetSubStringBySeparator(char Separator, int& iStart, FString& rSubString) const
{
	int Length = GetLength();
	if (iStart >= Length)
		return false;

	rSubString.Clear();

	while (iStart < Length)
	{
		char Char = m_Array[iStart++];
		if (Char == Separator)
			break;

		rSubString += Char;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Split
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FString::Split(FArray<FString>& rSubStrings, char Seperator) const
{
	int Index = 0;

	while (Index < GetLength())
	{
		while (m_Array[Index] == Seperator)
			if (++Index >= GetLength())
				return;

		FString SubString;

		while (Index < GetLength() && m_Array[Index] != Seperator)
			SubString += m_Array[Index++];

		rSubStrings.PushBack(SubString);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator >>
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputStream& operator >> (FInputStream& s, FString& o)
{
	uint16 Length = s.ReadLE<uint16>();
	o.SetLength(Length);
	s.Read(o.GetPtr(), Length);
	return s;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator <<
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FOutputStream& operator << (FOutputStream& s, const FString& o)
{
	uint16 Length = o.GetLength();
	s.WriteLE(Length);
	s.Write(o.GetPtr(), Length);
	return s;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include <framework/base/hash.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStringHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FStringHash::FStringHash()
{
	static uint32 EmptyHash = FHash32("");
	m_Hash = EmptyHash;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStringHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FStringHash::FStringHash(const char* pStr)
{
	m_Hash = FHash32(pStr);
#ifdef F_CONFIG_DEBUG
	m_String = pStr;
#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStringHash
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FStringHash::FStringHash(const FString& Str)
{
	m_Hash = FHash32(Str);
#ifdef F_CONFIG_DEBUG
	m_String = Str;
#endif
}
