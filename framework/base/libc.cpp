// ----------------------------------------------------------------
// File: libc.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cstdarg>
#include <ctime>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "random.h"
#include "string.h"
#include "libc.h"

#ifdef F_DISALLOW_COPY_AND_ASSIGN
	#define snprintf sprintf_s
	#define vsnprintf vsprintf_s
	
	int vsscanf(const char* str, const char* format, va_list arglist);
#endif

// ----------------------------------------------------------------
// Function:	FFrac
// Description: N/A
// ----------------------------------------------------------------
fp32 FFrac(fp32 v, fp32* pIntegerPart)
{
#ifdef F_PLATFORM_ANDROID
	fp64 i;
#else
	fp32 i;
#endif
	fp32 f = modf(v, &i);
	if (pIntegerPart)
		*pIntegerPart = i;
	return f;
}

// ----------------------------------------------------------------
// Function:	FFrac
// Description: N/A
// ----------------------------------------------------------------
fp64 FFrac(fp64 v, fp64* pIntegerPart)
{
	fp64 i;
	fp64 f = modf(v, &i);
	if (pIntegerPart)
		*pIntegerPart = i;
	return f;
}

// ----------------------------------------------------------------
// Function:	FCeil
// Description: N/A
// ----------------------------------------------------------------
fp32 FCeil(fp32 v)
{
	return ceil(v);
}

// ----------------------------------------------------------------
// Function:	FCeil
// Description: N/A
// ----------------------------------------------------------------
fp64 FCeil(fp64 v)
{
	return ceil(v);
}

// ----------------------------------------------------------------
// Function:	FFloor
// Description: N/A
// ----------------------------------------------------------------
fp32 FFloor(fp32 v)
{
	return floor(v);
}

// ----------------------------------------------------------------
// Function:	FFloor
// Description: N/A
// ----------------------------------------------------------------
fp64 FFloor(fp64 v)
{
	return floor(v);
}

// ----------------------------------------------------------------
// Function:	FRound
// Description: N/A
// ----------------------------------------------------------------
fp32 FRound(fp32 v)
{
	// TODO: Can be done really fast on x86
	return (v > 0.0f) ? floor(v + 0.5f) : ceil(v - 0.5f);
}

// ----------------------------------------------------------------
// Function:	FRound
// Description: N/A
// ----------------------------------------------------------------
fp64 FRound(fp64 v)
{
	// TODO: Can be done really fast on x86
	return (v > 0.0) ? floor(v + 0.5) : ceil(v - 0.5);
}

// ----------------------------------------------------------------
// Function:	FRoundInt
// Description: N/A
// ----------------------------------------------------------------
int FRoundInt(fp32 v)
{
	// TODO: Can be done really fast on x86
	return (int)FRound(v);
}

// ----------------------------------------------------------------
// Function:	FRoundInt
// Description: N/A
// ----------------------------------------------------------------
int FRoundInt(fp64 v)
{
	// TODO: Can be done really fast on x86
	return (int)FRound(v);
}

// ----------------------------------------------------------------
// Function:	FRoundNextPow2
// Description: N/A
// ----------------------------------------------------------------
uint32 FRoundNextPow2(uint32 n)
{
	n--;
	n |= n >> 1;
	n |= n >> 2;
	n |= n >> 4;
	n |= n >> 8;
	n |= n >> 16;
	n++;
	return n;
}

// ----------------------------------------------------------------
// Function:	FStrCopy
// Description: N/A
// ----------------------------------------------------------------
void FStrCopy(char* pDest, const char* pSrc, int BufferSize)
{
	strncpy(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Function:	FStrConcat
// Description: N/A
// ----------------------------------------------------------------
void FStrConcat(char* pDest, const char* pSrc, int BufferSize)
{
	strncat(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Function:	FStrFind
// Description: N/A
// ----------------------------------------------------------------
int FStrFind(const char* pStr, char ToFind)
{
	const char* pRes = strchr(pStr, ToFind);

	if (pRes)
		return int(pStr - pRes);

	return -1;
}

// ----------------------------------------------------------------
// Function:	FStrFind
// Description: N/A
// ----------------------------------------------------------------
int FStrFind(const char* pStr, const char* pToFind)
{
	const char* pRes = strstr(pStr, pToFind);

	if (pRes)
		return int(pStr - pRes);

	return -1;
}

// ----------------------------------------------------------------
// Function:	FStrLength
// Description: N/A
// ----------------------------------------------------------------
int FStrLength(const char* pSrc)
{
	return (int)strlen(pSrc);
}

// ----------------------------------------------------------------
// Function:	FStrCompare
// Description: N/A
// ----------------------------------------------------------------
int FStrCompare(const char* pStr0, const char* pStr1)
{
	return strcmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Function:	FStrCompare
// Description: N/A
// ----------------------------------------------------------------
int FStrCompare(const char* pStr0, const char* pStr1, int Max)
{
	return strncmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Function:	FStrToInt
// Description: N/A
// ----------------------------------------------------------------
int FStrToInt(const char* pStr)
{
	return atoi(pStr);
}

// ----------------------------------------------------------------
// Function:	FStrToFloat
// Description: N/A
// ----------------------------------------------------------------
fp32 FStrToFloat(const char* pStr)
{
	return (fp32)atof(pStr);
}

// ----------------------------------------------------------------
// Function:	FStrFormat
// Description: N/A
// ----------------------------------------------------------------
char* FStrFormat(char* pDest, int BufferSize, const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	vsnprintf(pDest, BufferSize, pFormat, ArgList);
	va_end(ArgList);
	return pDest;
}

// ----------------------------------------------------------------
// Function:	FStrFormatArgList
// Description: N/A
// ----------------------------------------------------------------
char* FStrFormatArgList(char* pDest, int BufferSize, const char* pFormat, va_list ArgList)
{
	vsnprintf(pDest, BufferSize, pFormat, ArgList);
	return pDest;
}

// ----------------------------------------------------------------
// Function:	FStrParse
// Description: N/A
// ----------------------------------------------------------------
int FStrParse(const char* pStr, const char* pFormat, ...)
{
	va_list ArgList;
	va_start(ArgList, pFormat);
	int Ret = vsscanf(pStr, pFormat, ArgList);
	va_end(ArgList);
	return Ret;
}

// ----------------------------------------------------------------
// Function:	FStrParseArgList
// Description: N/A
// ----------------------------------------------------------------
int FStrParseArgList(const char* pStr, const char* pFormat, va_list ArgList)
{
	return vsscanf(pStr, pFormat, ArgList);
}

// ----------------------------------------------------------------
// Function:	FMemZero
// Description: N/A
// ----------------------------------------------------------------
void FMemZero(void* pDest, int Size)
{
	memset(pDest, 0, Size);
}

// ----------------------------------------------------------------
// Function:	FMemFill
// Description: N/A
// ----------------------------------------------------------------
void FMemFill(void* pDest, int Size, uint8 Pattern)
{
	memset(pDest, Pattern, Size);
}

// ----------------------------------------------------------------
// Function:	FMemCopy
// Description: N/A
// ----------------------------------------------------------------
void FMemCopy(void* pDest, const void* pSrc, int Size)
{
//	F_ASSERT2((pSrc < pDest || pSrc >= (int8*)pDest+Size) && (pDest < pSrc || pDest >= (int8*)pSrc+Size), "Source and destination range can not overlap");
	memcpy(pDest, pSrc, Size);
}

// ----------------------------------------------------------------
// Function:	FMemEqual
// Description: N/A
// ----------------------------------------------------------------
bool FMemEqual(void* pPtr0, const void* pPtr1, int Size)
{
	return memcmp(pPtr0, pPtr1, Size) == 0;
}

// ----------------------------------------------------------------
// Function:	FIsGraph
// Description: N/A
// ----------------------------------------------------------------
bool FIsGraph(int Char)
{
	return Char >= 0 && Char < 256 && isgraph(Char) != 0;
}

// ----------------------------------------------------------------
// Function:	FIsAlpha
// Description: N/A
// ----------------------------------------------------------------
bool FIsAlpha(int Char)
{
	return isalpha(Char) != 0;
}

// ----------------------------------------------------------------
// Function:	FIsNumeric
// Description: N/A
// ----------------------------------------------------------------
bool FIsNumeric(int Char)
{
	return isdigit(Char) != 0;
}

// ----------------------------------------------------------------
// Function:	FIsUpper
// Description: N/A
// ----------------------------------------------------------------
bool FIsUpper(int Char)
{
	return isupper(Char) != 0;
}

// ----------------------------------------------------------------
// Function:	FIsLower
// Description: N/A
// ----------------------------------------------------------------
bool FIsLower(int Char)
{
	return islower(Char) != 0;
}

// ----------------------------------------------------------------
// Function:	FToUpper
// Description: N/A
// ----------------------------------------------------------------
char FToUpper(int Char)
{
	return toupper(Char);
}

// ----------------------------------------------------------------
// Function:	FToLower
// Description: N/A
// ----------------------------------------------------------------
char FToLower(int Char)
{
	return tolower(Char);
}

// ----------------------------------------------------------------
// Function:	FGetLocalTime
// Description: N/A
// ----------------------------------------------------------------
int64 FTimeGetLocalTime()
{
	return (int64)time(nullptr);
}
