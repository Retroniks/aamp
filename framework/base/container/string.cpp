// ----------------------------------------------------------------
// File: string.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <framework/base/io/stream.h>
#include <framework/base/time/time.h>
#include "staticstring.h"
#include "stringtools.h"
#include "string.h"

#ifdef F_PLATFORM_WINDOWS
#	define stricmp _stricmp
#	define strnicmp _strnicmp
#else
#	define stricmp strcasecmp
#	define strnicmp strncasecmp
#endif

// ----------------------------------------------------------------
// Function:	FString
// Description: N/A
// ----------------------------------------------------------------
FString::FString()
{
	m_Array.PushBack(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Function:	FString
// Description: N/A
// ----------------------------------------------------------------
FString::FString(const char* pString)
{
	m_Array.Append(pString, FStringTools::Length(pString) + 1);
}

// ----------------------------------------------------------------
// Function:	FString
// Description: N/A
// ----------------------------------------------------------------
FString::FString(const char* pString, int Length)
{
	m_Array.Append(pString, Length);

	// Remove trailing zeros
	while (Length-- > 0 && m_Array.GetLast() == 0)
		m_Array.PopBack();

	// Insert one trailing zero
	m_Array.PushBack(0);
}

// ----------------------------------------------------------------
// Function:	FString
// Description: N/A
// ----------------------------------------------------------------
FString::FString(const FString& String) : m_Array(String.m_Array)
{
}

// ----------------------------------------------------------------
// Function:	FString
// Description: N/A
// ----------------------------------------------------------------
FString::FString(const FStaticString& String)
{
	m_Array.Append(String.GetPtr(), String.GetLength() + 1);
}

// ----------------------------------------------------------------
// Function:	~FString
// Description: N/A
// ----------------------------------------------------------------
FString::~FString()
{
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
bool FString::operator == (const char* s) const
{
	return FStringTools::Compare(GetPtr(), s) == 0;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
bool FString::operator == (const FString& s) const
{
	if (GetLength() != s.GetLength())
		return false;

	return FStringTools::Compare(GetPtr(), s.GetPtr()) == 0;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: N/A
// ----------------------------------------------------------------
bool FString::operator != (const FString& String) const
{
	return !(*this == String);
}

// ----------------------------------------------------------------
// Function:	operator <
// Description: N/A
// ----------------------------------------------------------------
bool FString::operator < (const FString& s) const
{
	return FStringTools::Compare(GetPtr(), s.GetPtr()) < 0;
}

// ----------------------------------------------------------------
// Function:	operator >
// Description: N/A
// ----------------------------------------------------------------
bool FString::operator > (const FString& s) const
{
	return FStringTools::Compare(GetPtr(), s.GetPtr()) > 0;
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: N/A
// ----------------------------------------------------------------
FString FString::operator + (char Char) const
{
	FString Copy = *this;

	Copy.m_Array.PopBack();
	Copy.m_Array.PushBack(Char);
	Copy.m_Array.PushBack(0);

	return Copy;
}

// ----------------------------------------------------------------
// Function:	operator +
// Description: N/A
// ----------------------------------------------------------------
FString FString::operator + (const FString& String) const
{
	FString Copy = *this;

	Copy.m_Array.PopBack();
	Copy.m_Array.Append(String.m_Array);

	return Copy;
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: N/A
// ----------------------------------------------------------------
void FString::operator += (char Char)
{
	m_Array.GetLast() = Char; // Replace trailing zero
	m_Array.PushBack(0); // Insert trailing zero
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: N/A
// ----------------------------------------------------------------
void FString::operator += (const FString& String)
{
	m_Array.PopBack(); // Remove trailing zero
	m_Array.Append(String.m_Array);
}

// ----------------------------------------------------------------
// Function:	BeginsWith
// Description: N/A
// ----------------------------------------------------------------
bool FString::BeginsWith(const FString& Substring, bool bCaseSensitive) const
{
	const int SubLength = Substring.GetLength();
	if (SubLength == 0)
		return true;

	const int Length = GetLength();
	if (SubLength > Length)
		return false;

	const char* pString = m_Array.GetPtr();
	if (bCaseSensitive)
	{
		for (int i = 0; i < SubLength; i++)
			if (pString[i] != Substring[i])
				return false;
	}
	else
	{
		for (int i = 0; i < SubLength; i++)
			if (FStringTools::ToLower(pString[i]) != FStringTools::ToLower(Substring[i]))
				return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	EndsWith
// Description: N/A
// ----------------------------------------------------------------
bool FString::EndsWith(const FString& Substring, bool bCaseSensitive) const
{
	const int SubLength = Substring.GetLength();
	if (SubLength == 0)
		return true;

	const int Length = GetLength();
	if (SubLength > Length)
		return false;

	const char* pString = &m_Array[Length - SubLength];
	if (bCaseSensitive)
	{
		for (int i = 0; i < SubLength; i++)
			if (pString[i] != Substring[i])
				return false;
	}
	else
	{
		for (int i = 0; i < SubLength; i++)
			if (FStringTools::ToLower(pString[i]) != FStringTools::ToLower(Substring[i]))
				return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	InsertAt
// Description: N/A
// ----------------------------------------------------------------
void FString::InsertAt(int Index, char Char)
{
	m_Array.InsertAt(Index, Char);
}

// ----------------------------------------------------------------
// Function:	InsertAt
// Description: N/A
// ----------------------------------------------------------------
void FString::InsertAt(int Index, const FString& Text)
{
	const int Length = Text.GetLength();

	for (int i = 0; i < Length; i++)
		m_Array.InsertAt(Index + i, Text[i]);
}

// ----------------------------------------------------------------
// Function:	RemoveAt
// Description: N/A
// ----------------------------------------------------------------
void FString::RemoveAt(int i)
{
	F_ASSERT(i >= 0 && i < GetLength());

	m_Array.RemoveAt(i);
}

// ----------------------------------------------------------------
// Function:	RemoveRange
// Description: N/A
// ----------------------------------------------------------------
void FString::RemoveRange(int iStart, int iEnd)
{
	for (int i = iStart; i < iEnd; i++)
		RemoveAt(iStart);
}

// ----------------------------------------------------------------
// Function:	PopBack
// Description: N/A
// ----------------------------------------------------------------
void FString::PopBack(int nCount)
{
	F_ASSERT(GetLength() >= nCount);

	while (GetLength() > 0 && nCount-- > 0)
	{
		m_Array.PopBack();
		m_Array.GetLast() = 0;
	}
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FString::Clear()
{
	m_Array.Clear();
	m_Array.PushBack(0);
}

// ----------------------------------------------------------------
// Function:	OptimizeCapacity
// Description: N/A
// ----------------------------------------------------------------
void FString::OptimizeCapacity()
{
	m_Array.OptimizeCapacity();
}

// ----------------------------------------------------------------
// Function:	SetLength
// Description: N/A
// ----------------------------------------------------------------
void FString::SetLength(int Length)
{
	m_Array.PopBack();
	m_Array.SetNum(Length);
	m_Array.PushBack(0);
}

// ----------------------------------------------------------------
// Function:	IsEmpty
// Description: N/A
// ----------------------------------------------------------------
bool FString::IsEmpty() const
{
	return GetLength() == 0;
}

// ----------------------------------------------------------------
// Function:	IsNonEmpty
// Description: N/A
// ----------------------------------------------------------------
bool FString::IsNonEmpty() const
{
	return GetLength() > 0;
}

// ----------------------------------------------------------------
// Function:	IsValidIndex
// Description: N/A
// ----------------------------------------------------------------
bool FString::IsValidIndex(int Index) const
{
	return Index >= 0 && Index < GetLength();
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description: N/A
// ----------------------------------------------------------------
void FString::Reserve(int Length)
{
	// Reserve one extra byte for null termination
	m_Array.Reserve(Length + 1);
}

// ----------------------------------------------------------------
// Function:	MakeLowerCase
// Description: N/A
// ----------------------------------------------------------------
void FString::MakeLowerCase()
{
	for (int i = m_Array.GetNum(); i--;)
		m_Array[i] = FStringTools::ToLower(m_Array[i]);
}

// ----------------------------------------------------------------
// Function:	MakeUpperCase
// Description: N/A
// ----------------------------------------------------------------
void FString::MakeUpperCase()
{
	for (int i = m_Array.GetNum(); i--;)
		m_Array[i] = FStringTools::ToUpper(m_Array[i]);
}

// ----------------------------------------------------------------
// Function:	Format
// Description: N/A
// ----------------------------------------------------------------
const FString& FString::Format(const char* pFormat, ...)
{
	va_list ArgList;
	va_list ArgListCopy;

	va_start(ArgList, pFormat);
	va_copy(ArgListCopy, ArgList);

	const int Length = FStringTools::FormatArgList(nullptr, 0, pFormat, ArgList);
	if (Length > 0)
	{
		m_Array.SetNum(Length + 1);
		FStringTools::FormatArgList(m_Array.GetPtr(), m_Array.GetNum(), pFormat, ArgListCopy);
	}
	else
	{
		Clear();
	}

	va_end(ArgList);
	va_end(ArgListCopy);

	return *this;
}

// ----------------------------------------------------------------
// Function:	Parse
// Description: N/A
// ----------------------------------------------------------------
void FString::Parse(const char* pFormat, ...) const
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	FStringTools::ParseArgList(GetPtr(), pFormat, ArgList);
	va_end(ArgList);
}

// ----------------------------------------------------------------
// Function:	Trim
// Description: N/A
// ----------------------------------------------------------------
void FString::Trim()
{
	while (GetLength() > 0 && FStringTools::IsSpace(GetLast()))
		PopBack();

	while (GetLength() > 0 && FStringTools::IsSpace(GetFirst()))
		RemoveAt(0);
}

// ----------------------------------------------------------------
// Function:	TrimTrailing
// Description: N/A
// ----------------------------------------------------------------
void FString::TrimTrailing()
{
	while (GetLength() > 0 && FStringTools::IsSpace(GetLast()))
		PopBack();
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
int FString::Find(const FString& String, int iStart) const
{
	F_ASSERT(iStart >= 0 && iStart <= GetLength());

	for (int i = iStart; i <= GetLength() - String.GetLength(); i++)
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

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	FindCaseInsensitive
// Description: N/A
// ----------------------------------------------------------------
int FString::FindCaseInsensitive(const FString& String, int iStart) const
{
	F_ASSERT(iStart >= 0 && iStart <= GetLength());

	for (int i = iStart; i <= GetLength() - String.GetLength(); i++)
	{
		bool bFound = true;

		for (int j = 0; j < String.GetLength(); j++)
		{
			if (FStringTools::ToLower(m_Array[i + j]) != FStringTools::ToLower(String[j]))
			{
				bFound = false;
				break;
			}
		}

		if (bFound)
			return i;
	}

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
int FString::Find(char Char, int iStart) const
{
	const int Length = GetLength();

	F_ASSERT(iStart >= 0 && iStart <= Length);
	for (int i = iStart; i < Length; i++)
	{
		if (m_Array[i] == Char)
			return i;
	}

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	FindReverse
// Description: N/A
// ----------------------------------------------------------------
int FString::FindReverse(char Char, int iStart) const
{
	const int Length = GetLength();
	if (iStart < 0)
		iStart = FMax(0, Length - 1);

	F_ASSERT(iStart >= 0 && iStart <= Length);
	for (int i = iStart; i >= 0 && i < Length; i--)
	{
		if (m_Array[i] == Char)
			return i;
	}

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Replace
// Description: N/A
// ----------------------------------------------------------------
bool FString::Replace(char Replace, char With)
{
	bool bReplaced = false;

	for (int i = GetLength(); i--;)
	{
		if (m_Array[i] == Replace)
		{
			m_Array[i] = With;
			bReplaced = true;
		}
	}

	return bReplaced;
}

// ----------------------------------------------------------------
// Function:	Replace
// Description: N/A
// ----------------------------------------------------------------
bool FString::Replace(const FString& Replace, const FString& With)
{
	F_ASSERT(Replace.IsNonEmpty());

	bool bReplaced = false;
	int Position = 0;

	while ((Position = Find(Replace, Position)) != F_STRING_INVALID_POSITION)
	{
		for (int i = 0; i < Replace.GetLength(); i++)
			m_Array.RemoveAt(Position);

		for (int i = 0; i < With.GetLength(); i++)
			m_Array.InsertAt(Position++, With[i]);

		bReplaced = true;
	}

	return bReplaced;
}

// ----------------------------------------------------------------
// Function:	RemoveAll
// Description: N/A
// ----------------------------------------------------------------
void FString::RemoveAll(char Char)
{
	for (int i = GetLength(); i--;)
		if (m_Array[i] == Char)
			m_Array.RemoveAt(i);
}

// ----------------------------------------------------------------
// Function:	ParseInt32
// Description: N/A
// ----------------------------------------------------------------
int32 FString::ParseInt32() const
{
	return FStringTools::ParseInt32(GetPtr());
}

// ----------------------------------------------------------------
// Function:	ParseInt64
// Description: N/A
// ----------------------------------------------------------------
int64 FString::ParseInt64() const
{
	return FStringTools::ParseInt64(GetPtr());
}

// ----------------------------------------------------------------
// Function:	ParseFloat32
// Description: N/A
// ----------------------------------------------------------------
float32 FString::ParseFloat32() const
{
	return FStringTools::ParseFloat32(GetPtr());
}

// ----------------------------------------------------------------
// Function:	ParseFloat64
// Description: N/A
// ----------------------------------------------------------------
float64 FString::ParseFloat64() const
{
	return FStringTools::ParseFloat64(GetPtr());
}

// ----------------------------------------------------------------
// Function:	ParseBool
// Description: N/A
// ----------------------------------------------------------------
bool FString::ParseBool() const
{
	return FStringTools::ParseBool(GetPtr());
}

// ----------------------------------------------------------------
// Function:	GetLowerCase
// Description: N/A
// ----------------------------------------------------------------
FString FString::GetLowerCase() const
{
	FString String = *this;
	String.MakeLowerCase();
	return String;
}

// ----------------------------------------------------------------
// Function:	GetUpperCase
// Description: N/A
// ----------------------------------------------------------------
FString FString::GetUpperCase() const
{
	FString String = *this;
	String.MakeUpperCase();
	return String;
}

// ----------------------------------------------------------------
// Function:	GetSubstring
// Description: N/A
// ----------------------------------------------------------------
FString FString::GetSubstring(int iStart, int iEnd) const
{
	const int Length = GetLength();
	if (iEnd < 0)
		iEnd = Length;

	F_ASSERT(iStart >= 0 && iEnd <= Length && iEnd >= iStart);

	FString Substring;
	Substring.Reserve(iEnd - iStart);
	for (int i = iStart; i < iEnd; i++)
		Substring += m_Array[i];

	return Substring;
}

// ----------------------------------------------------------------
// Function:	GetSubstringBySeparator
// Description: N/A
// ----------------------------------------------------------------
bool FString::GetSubstringBySeparator(int& iStart, char Separator, FString& rSubstring) const
{
	const int Length = GetLength();
	if (iStart < 0 || iStart >= Length)
		return false;

	rSubstring.Clear();

	while (iStart < Length)
	{
		const char Char = m_Array[iStart++];
		if (Char == Separator)
			break;

		rSubstring += Char;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Split
// Description: N/A
// ----------------------------------------------------------------
void FString::Split(FArray<FString>& rSubstrings, char Seperator) const
{
	int Index = 0;

	while (Index < GetLength())
	{
		while (m_Array[Index] == Seperator)
			if (++Index >= GetLength())
				return;

		FString Substring;

		while (Index < GetLength() && m_Array[Index] != Seperator)
			Substring += m_Array[Index++];

		rSubstrings.PushBack(Substring);
	}
}

// ----------------------------------------------------------------
// Function:	Compare
// Description: N/A
// ----------------------------------------------------------------
int FString::Compare(const FString& Other) const
{
	return FStringTools::Compare(GetPtr(), Other.GetPtr());
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description: N/A
// ----------------------------------------------------------------
int FString::CompareCaseInsensitive(const FString& Other) const
{
	return FStringTools::CompareCaseInsensitive(GetPtr(), Other.GetPtr());
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: N/A
// ----------------------------------------------------------------
FReader& operator >> (FReader& rReader, FString& rStr)
{
	uint32 Length;
	rReader.ReadLE(Length);
	rStr.SetLength(Length);
	rReader.Read(rStr.GetPtr(), Length);
	return rReader;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
FWriter& operator << (FWriter& rWriter, const FString& Str)
{
	const uint32 Length = Str.GetLength();
	rWriter.WriteLE(Length);
	rWriter.Write(Str.GetPtr(), Length);
	return rWriter;
}
