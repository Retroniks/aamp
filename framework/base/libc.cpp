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
// Function:	Abs
// Description: None
// ----------------------------------------------------------------
int NFramework::Abs(int v)
{
	return abs(v);
}

// ----------------------------------------------------------------
// Function:	Abs
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Abs(fp32 v)
{
	return abs(v);
}

// ----------------------------------------------------------------
// Function:	Abs
// Description: None
// ----------------------------------------------------------------
fp64 NFramework::Abs(fp64 v)
{
	return abs(v);
}

// ----------------------------------------------------------------
// Function:	Sin
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Sin(fp32 v)
{
	return sin(v);
}

// ----------------------------------------------------------------
// Function:	Cos
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Cos(fp32 v)
{
	return cos(v);
}

// ----------------------------------------------------------------
// Function:	Tan
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Tan(fp32 v)
{
	return tan(v);
}

// ----------------------------------------------------------------
// Function:	ArcSin
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcSin(fp32 v)
{
	return asin(v);
}

// ----------------------------------------------------------------
// Function:	ArcCos
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcCos(fp32 v)
{
	return acos(v);
}

// ----------------------------------------------------------------
// Function:	ArcTan
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcTan(fp32 v)
{
	return atan(v);
}

// ----------------------------------------------------------------
// Function:	ArcTan2
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::ArcTan2(fp32 y, fp32 x)
{
	return atan2(y, x);
}

// ----------------------------------------------------------------
// Function:	Sqrt
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Sqrt(fp32 v)
{
	return sqrt(v);
}

// ----------------------------------------------------------------
// Function:	Log2
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Log2(fp32 v)
{
	return log(v) * 1.442695041f;
}

// ----------------------------------------------------------------
// Function:	Log10
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::Log10(fp32 v)
{
	return log(v);
}

// ----------------------------------------------------------------
// Function:	StringCopy
// Description: None
// ----------------------------------------------------------------
void NFramework::StringCopy(char *pDest, const char *pSrc, int BufferSize)
{
	strncpy(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Function:	StringConcat
// Description: None
// ----------------------------------------------------------------
void NFramework::StringConcat(char *pDest, const char *pSrc, int BufferSize)
{
	strncat(pDest, pSrc, BufferSize);
}

// ----------------------------------------------------------------
// Function:	StringFind
// Description: None
// ----------------------------------------------------------------
bool NFramework::StringFind(const char *pStr, const char *pToFind)
{
	return strstr(pStr, pToFind) != 0;
}

// ----------------------------------------------------------------
// Function:	StringLength
// Description: None
// ----------------------------------------------------------------
int NFramework::StringLength(const char *pSrc)
{
	return strlen(pSrc);
}

// ----------------------------------------------------------------
// Function:	StringCompare
// Description: None
// ----------------------------------------------------------------
int NFramework::StringCompare(const char *pStr0, const char *pStr1)
{
	return strcmp(pStr0, pStr1);
}

// ----------------------------------------------------------------
// Function:	StringCompare
// Description: None
// ----------------------------------------------------------------
int NFramework::StringCompare(const char *pStr0, const char *pStr1, int Max)
{
	return strncmp(pStr0, pStr1, Max);
}

// ----------------------------------------------------------------
// Function:	StringGetInt
// Description: None
// ----------------------------------------------------------------
int NFramework::StringGetInt(const char *pStr)
{
	return atoi(pStr);
}

// ----------------------------------------------------------------
// Function:	StringGetFloat
// Description: None
// ----------------------------------------------------------------
fp32 NFramework::StringGetFloat(const char *pStr)
{
	return (fp32)atof(pStr);
}

// ----------------------------------------------------------------
// Function:	StringSetInt
// Description: None
// ----------------------------------------------------------------
void NFramework::StringSetInt(char *pDest, int BufferSize, int v)
{
	StringFormat(pDest, BufferSize, "%i", v);
}

// ----------------------------------------------------------------
// Function:	StringSetFloat
// Description: None
// ----------------------------------------------------------------
void NFramework::StringSetFloat(char *pDest, int BufferSize, fp32 v)
{
	StringFormat(pDest, BufferSize, "%f", v);
}

// ----------------------------------------------------------------
// Function:	StringFormat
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
// Function:	StringFormatPtr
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
// Function:	MemFill
// Description: None
// ----------------------------------------------------------------
void NFramework::MemFill(void *pDest, uint8 Pattern, int Size)
{
	memset(pDest, Pattern, Size);
}

// ----------------------------------------------------------------
// Function:	MemCopy
// Description: None
// ----------------------------------------------------------------
void NFramework::MemCopy(void *pDest, const void *pSrc, int Size)
{
	memcpy(pDest, pSrc, Size);
}

// ----------------------------------------------------------------
// Function:	IsNumeric
// Description: None
// ----------------------------------------------------------------
bool NFramework::IsNumeric(char Char)
{
	return Char >= '0' && Char <= '9';
}

// ----------------------------------------------------------------
// Function:	GetLocalTime
// Description: None
// ----------------------------------------------------------------
int64 NFramework::GetLocalTime()
{
	return (int64)time(0x0);
}

// ----------------------------------------------------------------
// Function:	GenerateGuid
// Description: None
// ----------------------------------------------------------------
uint64 NFramework::GenerateGuid()
{
	uint32 a = Randomizer.RandomInt32();
	uint32 b = (uint32)GetLocalTime();
	return ((uint64)a << (uint64)32) | (uint64)b;
}

// ----------------------------------------------------------------
// Function:	GetStringFromGuid
// Description: None
// ----------------------------------------------------------------
CString NFramework::GetStringFromGuid(uint64 Guid)
{
	CString Str;
	Str.Format("%.8x%.8x", uint32(Guid >> 32), uint32(Guid & 0xFFFFFFFF));
	return Str;
}
