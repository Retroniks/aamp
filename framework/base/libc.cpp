// ----------------------------------------------------------------
// File: libc.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <ctime>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "random.h"
#include "libc.h"

#ifdef COMPILER_CL
#define snprintf sprintf_s
#define vsnprintf vsprintf_s
#endif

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
// Name:		Abs
// Description: None
// ----------------------------------------------------------------
fp64 NFramework::Abs(fp64 v)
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
// Name:		ArcTan2
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcTan2(fp32 y, fp32 x)
{
	return atan2(y, x);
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
void NFramework::StringCopy(char *pDest, const char *pSrc, int BufferSize)
{
	strncpy(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Name:		StringConcat
// Description: None
// ----------------------------------------------------------------
void NFramework::StringConcat(char *pDest, const char *pSrc, int BufferSize)
{
	strncat(pDest, pSrc, BufferSize);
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
// Name:		StringSetInt
// Description: None
// ----------------------------------------------------------------
void NFramework::StringSetInt(char *pDest, int BufferSize, int v)
{
	StringFormat(pDest, BufferSize, "%i", v);
}

// ----------------------------------------------------------------
// Name:		StringSetFloat
// Description: None
// ----------------------------------------------------------------
void NFramework::StringSetFloat(char *pDest, int BufferSize, fp32 v)
{
	StringFormat(pDest, BufferSize, "%f", v);
}

// ----------------------------------------------------------------
// Name:		StringFormat
// Description: None
// ----------------------------------------------------------------
char* NFramework::StringFormat(char *pDest, int BufferSize, const char *pFormat, ...)
{
	//va_list args;
	//va_start(args, pFormat);
	//vsnprintf(pDest, MaxBufferSize, pFormat, args);
	//va_end(args);
	vsnprintf(pDest, BufferSize, pFormat, (char*)(&pFormat) + sizeof(char*));
	return pDest;
}

// ----------------------------------------------------------------
// Name:		StringFormatPtr
// Description: None
// ----------------------------------------------------------------
char* NFramework::StringFormatPtr(char *pDest, int BufferSize, const char **pFormatsAndArgs, ... /* just for gcc wine */)
{
	//va_list args;
	//va_start(args, *pFormatsAndArgs);
	//vsnprintf(pDest, MaxBufferSize, *pFormatsAndArgs, args);
	//va_end(args);
	vsnprintf(pDest, BufferSize, *pFormatsAndArgs, (char*)(pFormatsAndArgs) + sizeof(char*));
	return pDest;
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

// ----------------------------------------------------------------
// Name:		IsNumeric
// Description: None
// ----------------------------------------------------------------
bool NFramework::IsNumeric(char Char)
{
	return Char >= '0' && Char <= '9';
}

// ----------------------------------------------------------------
// Name:		GetLocalTime
// Description: None
// ----------------------------------------------------------------
int64 NFramework::GetLocalTime()
{
	return (int64)time(0x0);
}

// ----------------------------------------------------------------
// Name:		GenerateGuid
// Description: None
// ----------------------------------------------------------------
uint64 NFramework::GenerateGuid()
{
	uint32 a = Randomizer.RandomInt32();
	uint32 b = (uint32)GetLocalTime();
	return ((uint64)a << (uint64)32) | (uint64)b;
}

// ----------------------------------------------------------------
// Name:		GetStringFromGuid
// Description: None
// ----------------------------------------------------------------
CString NFramework::GetStringFromGuid(uint64 Guid)
{
	CString Str;
	Str.Format("%.8x%.8x", uint32(Guid >> 32), uint32(Guid & 0xFFFFFFFF));
	return Str;
}
