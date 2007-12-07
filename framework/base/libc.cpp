// ----------------------------------------------------------------
// File: libc.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cmath>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include "libc.h"

// ----------------------------------------------------------------
// Name:		Abs
// Description: None
// ----------------------------------------------------------------
int NFramework::Abs(int v)
{
	return abs(v);
}

// ----------------------------------------------------------------
// Name:		Abs
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Abs(fp32 v)
{
	return abs(v);
}

// ----------------------------------------------------------------
// Name:		Sin
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Sin(fp32 v)
{
	return sin(v);
}

// ----------------------------------------------------------------
// Name:		Cos
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Cos(fp32 v)
{
	return cos(v);
}

// ----------------------------------------------------------------
// Name:		Tan
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Tan(fp32 v)
{
	return tan(v);
}

// ----------------------------------------------------------------
// Name:		ArcSin
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcSin(fp32 v)
{
	return asin(v);
}

// ----------------------------------------------------------------
// Name:		ArcCos
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcCos(fp32 v)
{
	return acos(v);
}

// ----------------------------------------------------------------
// Name:		ArcTan
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcTan(fp32 v)
{
	return atan(v);
}

// ----------------------------------------------------------------
// Name:		Sqrt
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Sqrt(fp32 v)
{
	return sqrt(v);
}

// ----------------------------------------------------------------
// Name:		Log2
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Log2(fp32 v)
{
	return log(v) * 1.442695041f;
}

// ----------------------------------------------------------------
// Name:		Log10
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Log10(fp32 v)
{
	return log(v);
}

// ----------------------------------------------------------------
// Name:		StringCopy
// Description: None
// ----------------------------------------------------------------
void NFramework::StringCopy(char *pDest, const char *pSrc)
{
	strcpy(pDest, pSrc);
}

// ----------------------------------------------------------------
// Name:		StringCopy
// Description: None
// ----------------------------------------------------------------
void NFramework::StringCopy(char *pDest, const char *pSrc, int Max)
{
	strncpy(pDest, pSrc, Max);
}

// ----------------------------------------------------------------
// Name:		StringFind
// Description: None
// ----------------------------------------------------------------
bool NFramework::StringFind(const char *pStr, const char *pToFind)
{
	return strstr(pStr, pToFind) != 0;
}

// ----------------------------------------------------------------
// Name:		StringLength
// Description: None
// ----------------------------------------------------------------
int NFramework::StringLength(const char *pSrc)
{
	return strlen(pSrc);
}

// ----------------------------------------------------------------
// Name:		StringCompare
// Description: None
// ----------------------------------------------------------------
int NFramework::StringCompare(const char *pStr0, const char *pStr1)
{
	return strcmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Name:		StringCompare
// Description: None
// ----------------------------------------------------------------
int NFramework::StringCompare(const char *pStr0, const char *pStr1, int Max)
{
	return strncmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Name:		StringGetInt
// Description: None
// ----------------------------------------------------------------
int NFramework::StringGetInt(const char *pStr)
{
	return atoi(pStr);
}

// ----------------------------------------------------------------
// Name:		StringGetFloat
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::StringGetFloat(const char *pStr)
{
	return (fp32)atof(pStr);
}

// ----------------------------------------------------------------
// Name:		StringFormat
// Description: None
// ----------------------------------------------------------------
char* NFramework::StringFormat(char *pDest, const char *pFormat, ...)
{
	vsprintf(pDest, pFormat, (char*)(&pFormat) + sizeof(int8*));
	return pDest;
}

// ----------------------------------------------------------------
// Name:		StringFormatArgList
// Description: None
// ----------------------------------------------------------------
char* NFramework::StringFormatArgList(char *pDst, const char **pFormat)
{
	vsprintf(pDst, *pFormat, (char*)(pFormat) + sizeof(int8*));
	return pDst;
}

// ----------------------------------------------------------------
// Name:		MemFill
// Description: None
// ----------------------------------------------------------------
void NFramework::MemFill(void *pDest, uint8 Pattern, int Size)
{
	memset(pDest, Pattern, Size);
}

// ----------------------------------------------------------------
// Name:		MemCopy
// Description: None
// ----------------------------------------------------------------
void NFramework::MemCopy(void *pDest, const void *pSrc, int Size)
{
	memcpy(pDest, pSrc, Size);
}
