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
#include "string.h"

#ifdef F_PLATFORM_WINDOWS
#	define stricmp _stricmp
#	define strnicmp _strnicmp
#else
#	define stricmp strcasecmp
#	define strnicmp strncasecmp
#endif

// ----------------------------------------------------------------
// Function:	IsPrint
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsPrint(char Char)
{
	return std::isprint((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsGraph
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsGraph(char Char)
{
	return std::isgraph((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsSpace
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsSpace(char Char)
{
	return std::isspace((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsAlpha
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsAlpha(char Char)
{
	return std::isalpha((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsNumeric
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsNumeric(char Char)
{
	return std::isdigit((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsAlphanumeric
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsAlphanumeric(char Char)
{
	return std::isalpha((unsigned char)Char) != 0 || std::isdigit((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsUpper
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsUpper(char Char)
{
	return std::isupper((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsLower
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::IsLower(char Char)
{
	return std::islower((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	ToUpper
// Description: N/A
// ----------------------------------------------------------------
char FStringTools::ToUpper(char Char)
{
	return (char)std::toupper(Char);
}

// ----------------------------------------------------------------
// Function:	ToLower
// Description: N/A
// ----------------------------------------------------------------
char FStringTools::ToLower(char Char)
{
	return (char)std::tolower(Char);
}

// ----------------------------------------------------------------
// Function:	ParseInt32
// Description: N/A
// ----------------------------------------------------------------
int32 FStringTools::ParseInt32(const char* pStr)
{
	return std::atoi(pStr);
}

// ----------------------------------------------------------------
// Function:	ParseInt64
// Description: N/A
// ----------------------------------------------------------------
int64 FStringTools::ParseInt64(const char* pStr)
{
	return std::atoll(pStr);
}

// ----------------------------------------------------------------
// Function:	ParseBool
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::ParseBool(const char* pStr)
{
	F_ASSERT(pStr[0] != 0); // We don't want an empty string here

	if (pStr[1] != 0)
	{
		if (CompareCaseInsensitive(pStr, "true") == 0)
			return true;
		if (CompareCaseInsensitive(pStr, "false") == 0)
			return false;
	}

	return std::atoi(pStr) != 0;
}

// ----------------------------------------------------------------
// Function:	ParseFloat
// Description: N/A
// ----------------------------------------------------------------
fp32 FStringTools::ParseFloat(const char* pStr)
{
	return (fp32)std::atof(pStr);
}

// ----------------------------------------------------------------
// Function:	Copy
// Description: N/A
// ----------------------------------------------------------------
void FStringTools::Copy(char* pDest, const char* pSrc, int BufferSize)
{
	std::strncpy(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Function:	Concat
// Description: N/A
// ----------------------------------------------------------------
void FStringTools::Concat(char* pDest, const char* pSrc, int BufferSize)
{
	std::strncat(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Find(const char* pStr, char ToFind)
{
	const char* pRes = std::strchr(pStr, ToFind);

	if (pRes)
		return int(pRes - pStr);

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Find(const char* pStr, const char* pToFind)
{
	const char* pRes = std::strstr(pStr, pToFind);

	if (pRes)
		return int(pRes - pStr);

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	FindReverse
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::FindReverse(const char* pStr, char ToFind)
{
	const char* pRes = std::strrchr(pStr, ToFind);

	if (pRes)
		return int(pRes - pStr);

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Length
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Length(const char* pSrc)
{
	return (int)std::strlen(pSrc);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Compare(const char* pStr0, const char* pStr1)
{
	return std::strcmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Compare(const char* pStr0, const char* pStr1, int Max)
{
	return std::strncmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::CompareCaseInsensitive(const char* pStr0, const char* pStr1)
{
	return stricmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::CompareCaseInsensitive(const char* pStr0, const char* pStr1, int Max)
{
	return strnicmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Function:	Format
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Format(char* pDest, int BufferSize, const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	const int nWritten = std::vsnprintf(pDest, BufferSize, pFormat, ArgList);
	va_end(ArgList);
	return nWritten;
}

// ----------------------------------------------------------------
// Function:	FormatArgList
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::FormatArgList(char* pDest, int BufferSize, const char* pFormat, va_list ArgList)
{
	return std::vsnprintf(pDest, BufferSize, pFormat, ArgList);
}

// ----------------------------------------------------------------
// Function:	Parse
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::Parse(const char* pStr, const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	const int ReturnValue = std::vsscanf(pStr, pFormat, ArgList);
	va_end(ArgList);
	return ReturnValue;
}

// ----------------------------------------------------------------
// Function:	ParseArgList
// Description: N/A
// ----------------------------------------------------------------
int FStringTools::ParseArgList(const char* pStr, const char* pFormat, va_list ArgList)
{
	return std::vsscanf(pStr, pFormat, ArgList);
}

// ----------------------------------------------------------------
// Function:	FormatThousands
// Description: N/A
// ----------------------------------------------------------------
FString FStringTools::FormatThousands(int64 Number, char ThousandsSymbol)
{
	FString Str;

	if (Number < 0) {
		Str += '-';
		Str += FStringTools::FormatThousands(-Number);
		return Str;
	}
	if (Number < 1000) {
		Str.Format("%d", Number);
		return Str;
	}

	Str += FStringTools::FormatThousands(Number / 1000);
	Str += FStringFormat("%c%03d", ThousandsSymbol, Number % 1000);

	return Str;
}

// ----------------------------------------------------------------
// Function:	FormatSizeAutomatic
// Description: Format bytes into kibi, mibi and gibi-bytes
// ----------------------------------------------------------------
FString FStringTools::FormatSizeAutomatic(uint64 Bytes)
{
	const char* ppUnits[] = { "B", "KiB", "MiB", "GiB", nullptr };
	fp64 Size = fp64(Bytes);
	int iUnit = 0;

	while (Size > 1024.0 && ppUnits[iUnit + 1] != nullptr)
	{
		Size /= 1024.0;
		iUnit++;
	}

	if (iUnit == 0)
		return FStringFormat("%i %s", (int)Bytes, ppUnits[iUnit]);
	else
		return FStringFormat("%.2f %s", Size, ppUnits[iUnit]);
}

// ----------------------------------------------------------------
// Function:	FormatTimeAutomatic
// Description: N/A
// ----------------------------------------------------------------
FString FStringTools::FormatTimeAutomatic(const FTime& ElapsedTime)
{
	if (ElapsedTime < 1.0)
	{
		// Miliseconds
		return FStringFormat("%i milliseconds", int(ElapsedTime * 1000.0 + 0.5));
	}
	else if (ElapsedTime < 60.0)
	{
		// Seconds
		return FStringFormat("%.02f seconds", ElapsedTime);
	}
	else if (ElapsedTime < 3600.0)
	{
		// Minutes
		return FStringFormat("%i minutes %i seconds", int(ElapsedTime) / 60, int(ElapsedTime) % 60);
	}
	else
	{
		// Hours
		return FStringFormat("%i hours %i minutes %i seconds", int(ElapsedTime) / 3600, int(ElapsedTime) / 60 % 60, int(ElapsedTime) % 60);
	}
}

// ----------------------------------------------------------------
// Function:	ExpandEnvironmentVariables
// Description: N/A
// ----------------------------------------------------------------
FString FStringTools::ExpandEnvironmentVariables(const FString& In)
{
	FString Out;
	int FindStart = 0;

	while (true)
	{
		const int EnvStart = In.Find('%', FindStart);
		const int EnvEnd = In.Find('%', EnvStart + 1);
		if (EnvStart != -1 && EnvEnd != -1)
		{
			const auto EnvVariable = In.GetSubstring(EnvStart + 1, EnvEnd);
			const char* pEnvValue = getenv(EnvVariable.GetPtr());

			Out += In.GetSubstring(FindStart, EnvStart);
			Out += pEnvValue == NULL ? "NULL" : pEnvValue;
			FindStart = EnvEnd + 1;
		}
		else
		{
			Out += In.GetSubstring(FindStart);
			break;
		}
	}

	return Out;
}

// ----------------------------------------------------------------
// Function:	MatchWildcards
// Description: N/A
// ----------------------------------------------------------------
bool FStringTools::MatchWildcards(const char* pString, const char* pPattern)
{
	// http://www.codeproject.com/Articles/188256/A-Simple-Wildcard-Matching-Function

	const char *mp = nullptr;
	const char *cp = nullptr;

	while (*pString)
	{
		if (*pPattern == '*')
		{
			if (!*++pPattern)
				return true;
			mp = pPattern;
			cp = pString + 1;
		}
		else if (*pPattern == '?' || *pPattern == *pString)
		{
			pPattern++;
			pString++;
		}
		else if (!cp)
			return false;
		else
		{
			pPattern = mp;
			pString = cp++;
		}
	}

	while (*pPattern == '*')
		pPattern++;

	return !*pPattern;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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
	F_ASSERT(iStart >= 0 && iStart < GetLength());

	for (int i = iStart; i < GetLength(); i++)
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
	if (iStart < 0)
		iStart = GetLength() - 1;

	F_ASSERT(iStart >= 0 && iStart < GetLength());

	for (int i = iStart + 1; i--;)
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
// Function:	ParseFloat
// Description: N/A
// ----------------------------------------------------------------
fp32 FString::ParseFloat() const
{
	return FStringTools::ParseFloat(GetPtr());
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
