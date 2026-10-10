// ----------------------------------------------------------------
// File: stringtools.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <framework/base/math/math.h>
#include <framework/base/time/time.h>
#include "stringtools.h"
#include "string.h"
#include "stringview.h"

#ifdef F_PLATFORM_WINDOWS
#	define stricmp _stricmp
#	define strnicmp _strnicmp
#else
#	define stricmp strcasecmp
#	define strnicmp strncasecmp
#endif

// ----------------------------------------------------------------
// Function:	IsPrint
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsPrint(char Char)
{
	return std::isprint((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsGraph
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsGraph(char Char)
{
	return std::isgraph((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsSpace
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsSpace(char Char)
{
	return std::isspace((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsAlpha
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsAlpha(char Char)
{
	return std::isalpha((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsNumeric
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsNumeric(char Char)
{
	return std::isdigit((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsAlphanumeric
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsAlphanumeric(char Char)
{
	return std::isalpha((unsigned char)Char) != 0 || std::isdigit((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsUpper
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsUpper(char Char)
{
	return std::isupper((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	IsLower
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::IsLower(char Char)
{
	return std::islower((unsigned char)Char) != 0;
}

// ----------------------------------------------------------------
// Function:	ToUpper
// Description:	N/A
// ----------------------------------------------------------------
char FStringTools::ToUpper(char Char)
{
	return char(std::toupper(uint8(Char)));
}

// ----------------------------------------------------------------
// Function:	ToLower
// Description:	N/A
// ----------------------------------------------------------------
char FStringTools::ToLower(char Char)
{
	return char(std::tolower(uint8(Char)));
}

// ----------------------------------------------------------------
// Function:	ParseInt32
// Description:	N/A
// ----------------------------------------------------------------
int32 FStringTools::ParseInt32(const char* pStr)
{
	return std::atoi(pStr);
}

// ----------------------------------------------------------------
// Function:	ParseInt64
// Description:	N/A
// ----------------------------------------------------------------
int64 FStringTools::ParseInt64(const char* pStr)
{
	return std::atoll(pStr);
}

// ----------------------------------------------------------------
// Function:	ParseBool
// Description:	N/A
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
// Function:	ParseFloat32
// Description:	N/A
// ----------------------------------------------------------------
float32 FStringTools::ParseFloat32(const char* pStr)
{
	return float32(std::atof(pStr));
}

// ----------------------------------------------------------------
// Function:	ParseFloat32Prefix
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::ParseFloat32Prefix(const char* pStr, float32& rValue, const char*& rpEnd)
{
	const char* const pStart = SkipWhitespace(pStr);
	char* pEnd = nullptr;
	const float32 Value = std::strtof(pStart, &pEnd);
	if (pEnd == pStart || !FMath::IsFinite(Value))
		return false;

	rValue = Value;
	rpEnd = pEnd;

	return true;
}

// ----------------------------------------------------------------
// Function:	ParseInt32Prefix
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::ParseInt32Prefix(const char* pStr, int32& rValue, const char*& rpEnd)
{
	const char* pCurrent = SkipWhitespace(pStr);
	const bool bNegative = *pCurrent == '-';
	if (bNegative || *pCurrent == '+')
		pCurrent++;
	if (!IsNumeric(*pCurrent))
		return false;

	const int64 Min = FNumericLimits<int32>::GetMin();
	const int64 Max = FNumericLimits<int32>::GetMax();
	const int64 MaxMagnitude = -Min;
	int64 Value = 0;

	while (IsNumeric(*pCurrent))
	{
		const int64 Digit = int64(*pCurrent - '0');
		if (Value > (MaxMagnitude - Digit) / 10)
			return false;
		Value = Value * 10 + Digit;
		pCurrent++;
	}

	if (!bNegative && Value > Max)
		return false;

	rValue = Value == MaxMagnitude ? int32(Min) : bNegative ? -int32(Value) : int32(Value);
	rpEnd = pCurrent;

	return true;
}

// ----------------------------------------------------------------
// Function:	ParseFloat64
// Description:	N/A
// ----------------------------------------------------------------
float64 FStringTools::ParseFloat64(const char* pStr)
{
	return float64{std::atof(pStr)};
}

// ----------------------------------------------------------------
// Function:	SkipWhitespace
// Description:	N/A
// ----------------------------------------------------------------
const char* FStringTools::SkipWhitespace(const char* pStr)
{
	while (IsSpace(*pStr))
		pStr++;

	return pStr;
}

// ----------------------------------------------------------------
// Function:	Copy
// Description:	N/A
// ----------------------------------------------------------------
void FStringTools::Copy(char* pDest, const char* pSrc, int BufferSize)
{
	F_ASSERT(BufferSize > 0);

	std::strncpy(pDest, pSrc, BufferSize);
	pDest[BufferSize - 1] = 0;
}

// ----------------------------------------------------------------
// Function:	Concat
// Description:	N/A
// ----------------------------------------------------------------
void FStringTools::Concat(char* pDest, const char* pSrc, int BufferSize)
{
	F_ASSERT(BufferSize > 0);

	// BufferSize is the size of pDest, not the number of characters to append
	const int Available = BufferSize - Length(pDest) - 1;
	if (Available > 0)
		std::strncat(pDest, pSrc, Available);
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Find(const char* pStr, const char* pToFind)
{
	const char* pRes = std::strstr(pStr, pToFind);

	if (pRes)
		return int(pRes - pStr);

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Find(const FStringView& String, char ToFind, int iStart)
{
	F_ASSERT(iStart >= 0 && iStart <= String.GetLength());

	for (int i = iStart; i < String.GetLength(); i++)
	{
		if (String[i] == ToFind)
			return i;
	}

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Find(const FStringView& String, const FStringView& ToFind, int iStart)
{
	F_ASSERT(iStart >= 0 && iStart <= String.GetLength());

	for (int i = iStart; i <= String.GetLength() - ToFind.GetLength(); i++)
	{
		bool bFound = true;

		for (int j = 0; j < ToFind.GetLength(); j++)
		{
			if (String[i + j] != ToFind[j])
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
// Function:	FindCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::FindCaseInsensitive(const FStringView& String, const FStringView& ToFind, int iStart)
{
	F_ASSERT(iStart >= 0 && iStart <= String.GetLength());

	for (int i = iStart; i <= String.GetLength() - ToFind.GetLength(); i++)
	{
		bool bFound = true;

		for (int j = 0; j < ToFind.GetLength(); j++)
		{
			if (ToLower(String[i + j]) != ToLower(ToFind[j]))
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
// Function:	FindReverse
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::FindReverse(const char* pStr, char ToFind)
{
	const char* pRes = std::strrchr(pStr, ToFind);

	if (pRes)
		return int(pRes - pStr);

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	FindReverse
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::FindReverse(const FStringView& String, char ToFind, int iStart)
{
	if (iStart < 0)
		iStart = FMax(0, String.GetLength() - 1);

	F_ASSERT(iStart >= 0 && iStart <= String.GetLength());
	for (int i = iStart; i >= 0 && i < String.GetLength(); i--)
	{
		if (String[i] == ToFind)
			return i;
	}

	return F_STRING_INVALID_POSITION;
}

// ----------------------------------------------------------------
// Function:	Length
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Length(const char* pSrc)
{
	return (int)std::strlen(pSrc);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Compare(const char* pStr0, const char* pStr1)
{
	return std::strcmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Compare(const char* pStr0, const char* pStr1, int Max)
{
	return std::strncmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Function:	Compare
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::Compare(const FStringView& String0, const FStringView& String1)
{
	const int Length = FMin(String0.GetLength(), String1.GetLength());
	for (int i = 0; i < Length; i++)
	{
		const int Difference = int(uint8(String0[i])) - int(uint8(String1[i]));
		if (Difference != 0)
			return Difference;
	}

	return String0.GetLength() - String1.GetLength();
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::CompareCaseInsensitive(const char* pStr0, const char* pStr1)
{
	return stricmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::CompareCaseInsensitive(const char* pStr0, const char* pStr1, int Max)
{
	return strnicmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Function:	CompareCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::CompareCaseInsensitive(const FStringView& String0, const FStringView& String1)
{
	const int Length = FMin(String0.GetLength(), String1.GetLength());
	for (int i = 0; i < Length; i++)
	{
		const int Difference = int(uint8(ToLower(String0[i]))) - int(uint8(ToLower(String1[i])));
		if (Difference != 0)
			return Difference;
	}

	return String0.GetLength() - String1.GetLength();
}

// ----------------------------------------------------------------
// Function:	Format
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::FormatArgList(char* pDest, int BufferSize, const char* pFormat, va_list ArgList)
{
	return std::vsnprintf(pDest, BufferSize, pFormat, ArgList);
}

// ----------------------------------------------------------------
// Function:	Parse
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
int FStringTools::ParseArgList(const char* pStr, const char* pFormat, va_list ArgList)
{
	return std::vsscanf(pStr, pFormat, ArgList);
}

// ----------------------------------------------------------------
// Function:	FormatThousands
// Description:	N/A
// ----------------------------------------------------------------
FString FStringTools::FormatThousands(int64 Number, char ThousandsSymbol)
{
	FString Str;

	if (Number < 0) {
		Str += '-';
		Str += FStringTools::FormatThousands(-Number, ThousandsSymbol);
		return Str;
	}
	if (Number < 1000) {
		Str.Format("%d", int(Number));
		return Str;
	}

	Str += FStringTools::FormatThousands(Number / 1000, ThousandsSymbol);
	Str += FStringFormat("%c%03d", ThousandsSymbol, int(Number % 1000));

	return Str;
}

// ----------------------------------------------------------------
// Function:	FormatSizeAutomatic
// Description:	Format bytes into kibi, mibi and gibi-bytes
// ----------------------------------------------------------------
FString FStringTools::FormatSizeAutomatic(uint64 Bytes)
{
	const char* ppUnits[] = { "B", "KiB", "MiB", "GiB", nullptr };
	float64 Size = float64(Bytes);
	int iUnit = 0;

	while (Size >= 1024.0 && ppUnits[iUnit + 1] != nullptr)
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
// Function:	FormatDurationAutomatic
// Description:	N/A
// ----------------------------------------------------------------
FString FStringTools::FormatDurationAutomatic(const FDuration& ElapsedTime)
{
	const float64 Seconds = ElapsedTime.ToSecondsF64();
	if (Seconds < 1.0)
	{
		// Miliseconds
		return FStringFormat("%i milliseconds", int(ElapsedTime.ToMillisecondsF64() + 0.5));
	}
	else if (Seconds < 60.0)
	{
		// Seconds
		return FStringFormat("%.02f seconds", Seconds);
	}
	else if (Seconds < 3600.0)
	{
		// Minutes
		return FStringFormat("%i minutes %i seconds", int(Seconds) / 60, int(Seconds) % 60);
	}
	else
	{
		// Hours
		return FStringFormat("%i hours %i minutes %i seconds", int(Seconds) / 3600, int(Seconds) / 60 % 60, int(Seconds) % 60);
	}
}

// ----------------------------------------------------------------
// Function:	GetCanonicalName
// Description:	N/A
// ----------------------------------------------------------------
FString FStringTools::GetCanonicalName(const FString& DisplayName)
{
	FString Name;
	Name.Reserve(DisplayName.GetLength());

	bool bNewWord = true;
	for (int i = 0; i < DisplayName.GetLength(); i++)
	{
		const uint8 Byte = uint8(DisplayName[i]);
		if (Byte >= 0x80)
			continue;

		const char Char = char(Byte);
		if (IsAlphanumeric(Char))
		{
			Name += bNewWord ? ToUpper(Char) : ToLower(Char);
			bNewWord = false;
		}
		else
		{
			bNewWord = true;
		}
	}

	return Name;
}

// ----------------------------------------------------------------
// Function:	ExpandEnvironmentVariables
// Description:	N/A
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
// Function:	MatchWildcardsImpl
// Description:	N/A
// ----------------------------------------------------------------
static bool MatchWildcardsImpl(const char* pString, const char* pPattern, bool bCaseSensitive)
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
		else if (*pPattern == '?' || *pPattern == *pString || (!bCaseSensitive && FStringTools::ToLower(*pPattern) == FStringTools::ToLower(*pString)))
		{
			pPattern++;
			pString++;
		}
		else if (!cp)
		{
			return false;
		}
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

// ----------------------------------------------------------------
// Function:	MatchWildcards
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::MatchWildcards(const char* pString, const char* pPattern)
{
	return MatchWildcardsImpl(pString, pPattern, true);
}

// ----------------------------------------------------------------
// Function:	MatchWildcardsCaseInsensitive
// Description:	N/A
// ----------------------------------------------------------------
bool FStringTools::MatchWildcardsCaseInsensitive(const char* pString, const char* pPattern)
{
	return MatchWildcardsImpl(pString, pPattern, false);
}

// ----------------------------------------------------------------
// Function:	DecodeUtf8Codepoint
// Description:	Decodes one UTF-8 codepoint and returns bytes consumed (1-4)
// ----------------------------------------------------------------
int FStringTools::DecodeUtf8Codepoint(const char* pStr, uint32& rCodepoint)
{
	const uint8 B0 = uint8(pStr[0]);

	if (B0 < 0x80)
	{
		// Single-byte (ASCII)
		rCodepoint = B0;
		return 1;
	}
	else if ((B0 & 0xE0) == 0xC0)
	{
		// Two-byte sequence
		const uint8 B1 = uint8(pStr[1]);
		if ((B1 & 0xC0) == 0x80)
		{
			const uint32 Codepoint = uint32(B0 & 0x1F) << 6 | uint32(B1 & 0x3F);
			if (Codepoint >= 0x80)
			{
				rCodepoint = Codepoint;
				return 2;
			}
		}
	}
	else if ((B0 & 0xF0) == 0xE0)
	{
		// Three-byte sequence
		const uint8 B1 = uint8(pStr[1]);
		const uint8 B2 = uint8(pStr[2]);
		if ((B1 & 0xC0) == 0x80 && (B2 & 0xC0) == 0x80)
		{
			const uint32 Codepoint = uint32(B0 & 0x0F) << 12 | uint32(B1 & 0x3F) << 6 | uint32(B2 & 0x3F);
			if (Codepoint >= 0x800 && (Codepoint < 0xD800 || Codepoint > 0xDFFF))
			{
				rCodepoint = Codepoint;
				return 3;
			}
		}
	}
	else if ((B0 & 0xF8) == 0xF0)
	{
		// Four-byte sequence
		const uint8 B1 = uint8(pStr[1]);
		const uint8 B2 = uint8(pStr[2]);
		const uint8 B3 = uint8(pStr[3]);
		if ((B1 & 0xC0) == 0x80 && (B2 & 0xC0) == 0x80 && (B3 & 0xC0) == 0x80)
		{
			const uint32 Codepoint = uint32(B0 & 0x07) << 18 | uint32(B1 & 0x3F) << 12 | uint32(B2 & 0x3F) << 6 | uint32(B3 & 0x3F);
			if (Codepoint >= 0x10000 && Codepoint <= 0x10FFFF)
			{
				rCodepoint = Codepoint;
				return 4;
			}
		}
	}

	// Invalid sequence — emit replacement character and skip one byte
	rCodepoint = 0xFFFD;
	return 1;
}

// ----------------------------------------------------------------
// Function:	GetUtf8PrevCodepointSize
// Description:	Returns byte size of the UTF-8 codepoint before BytePos
// ----------------------------------------------------------------
int FStringTools::GetUtf8PrevCodepointSize(const char* pStr, int BytePos)
{
	F_ASSERT(BytePos > 0);
	int Size = 0;
	do
	{
		Size++;
		BytePos--;
	}
	while (BytePos > 0 && (uint8(pStr[BytePos]) & 0xC0) == 0x80);
	return Size;
}
