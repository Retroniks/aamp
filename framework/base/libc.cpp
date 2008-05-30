// ----------------------------------------------------------------
// File: libc.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include "libc.h"

#ifdef COMPILER_CL

#define snprintf sprintf_s
#define vsnprintf vsprintf_s

int vsscanf(const char *src, const char *format, va_list argPtr)
{
	// http://www.codeguru.com/Cpp/Cpp/string/comments.php/c5631/?thread=61724

	// Get an upper bound for the # of args
	size_t count = 0;
	const char* p = format;

	while(1)
	{
		char c = *(p++);
		if (c == 0) 
			break;

		if (c == '%' && (p[0] != '*' && p[0] != '%')) 
			++count;
	}

	if (count <= 0)
		return 0;

	int result;

	// copy stack pointer
	_asm
	{
		mov esi, esp;
	}

	// push variable parameters pointers on stack
	for (int i = count - 1; i >= 0; --i)
	{
		_asm
		{
			mov eax, dword ptr[i];
			mov ecx, dword ptr [argPtr];
			mov edx, dword ptr [ecx+eax*4];
			push edx;
		}
	}

	int stackAdvance = (2 + count) * 4;

	_asm
	{
		// now push on the fixed params
		mov eax, dword ptr [format];
		push eax;
		mov eax, dword ptr [src];
		push eax;

		// call fscanf, and more the result in to result
		call dword ptr [sscanf];
		mov result, eax;

		// restore stack pointer
		mov eax, dword ptr[stackAdvance];
		add esp, eax;
		//mov esp, esi;
	}

	return result;
}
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
	return fabs(v);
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
// Name:		StringFormat
// Description: None
// ----------------------------------------------------------------
char* NFramework::StringFormat(char *pDest, int MaxBufferSize, const char *pFormat, ...)
{
	va_list args;
	va_start(args, pFormat);
	vsnprintf(pDest, MaxBufferSize, pFormat, args);
	va_end(args);
	return pDest;
}

// ----------------------------------------------------------------
// Name:		StringFormatPtr
// Description: None
// ----------------------------------------------------------------
char* NFramework::StringFormatPtr(char *pDest, int MaxBufferSize, const char **pFormatsAndArgs, ... /* just for gcc wine */)
{
	va_list args;
	va_start(args, *pFormatsAndArgs);
	vsnprintf(pDest, MaxBufferSize, *pFormatsAndArgs, args);
	va_end(args);
	return pDest;
}

// ----------------------------------------------------------------
// Name:		StringScan
// Description: None
// ----------------------------------------------------------------
int NFramework::StringScan(const char *pStr, const char *pFormat, ...)
{
	va_list args;
	va_start(args, pFormat);
	int res = vsscanf(pStr, pFormat, args);
	va_end(args);
	return res;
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
