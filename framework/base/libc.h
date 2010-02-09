// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: libc.h
// Desc: Contains basic libc abstraction to improve compile times
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_LIBC
#define FRAMEWORK_LIBC

#include "base.h"

namespace NFramework
{
	class CString;

	// Absolute value
	int Abs(int);
	// Absolute value
	fp32 Abs(fp32);
	// Absolute value
	fp64 Abs(fp64);
	// Sinus in radians
	fp32 Sin(fp32);
	// Cosinus in radians
	fp32 Cos(fp32);
	// Tangent in radians
	fp32 Tan(fp32);
	// Arc sinus
	fp32 ArcSin(fp32);
	// Arc cosinus
	fp32 ArcCos(fp32);
	// Arc tangens
	fp32 ArcTan(fp32);
	// Arc tangens
	fp32 ArcTan2(fp32, fp32);
	// Power of
	fp32 Pow(fp32, fp32);
	// Square root
	fp32 Sqrt(fp32);
	// 1 / square root
	fp32 SqrtInv(fp32);
	// 1 / square root approximation
	fp32 SqrtInvFast(fp32);
	// Log 2
	fp32 Log2(fp32);
	// Log 10
	fp32 Log10(fp32);
	// Ceil of a float value
	fp32 Ceil(fp32);
	// Floor of a float value
	fp32 Floor(fp32);
	// Returns the sign of a float value
	fp32 Sign(fp32);
	// Round float to nearest integer value
	fp32 Round(fp32);
	// Round float to the smallest power of two greater than the specified value
	uint32 RoundToGreaterPow2(uint32);
	// Returns true if the specified integer is a power of two
	bool IsPow2(int);

	// Returns true if a characters is a alphabetic character
	bool IsAlpha(char Char);
	// Returns true if a characters is a numeric character
	bool IsNumeric(char Char);
	// Converts parameter c to its uppercase equivalent
	char ToUpper(char Char);
	// Converts parameter c to its lowercase equivalent
	char ToLower(char Char);

	// Copy c-string from pSrc to pDest
	void StringCopy(char *pDest, const char *pSrc, int BufferSize);
	// Concatenate c-string pStc to pDest
	void StringConcat(char *pDest, const char *pSrc, int BufferSize);
	//
	int StringFind(const char *pStr, char ToFind);
	//
	int StringFind(const char *pStr, const char *pToFind);
	//
	int StringLength(const char *pSrc);
	//
	int StringCompare(const char *pStr0, const char *pStr1);
	//
	int StringCompare(const char *pStr0, const char *pStr1, int Max);
	//
	int StringGetInt(const char *pStr);
	//
	fp32 StringGetFloat(const char *pStr);
	//
	void StringSetInt(char *pDest, int BufferSize, int v);
	//
	void StringSetFloat(char *pDest, int BufferSize, fp32 v);
	//
	char* StringFormat(char *pDest, int BufferSize, const char *pFormat, ...);
	//
	char* StringFormatPtr(char *pDest, int BufferSize, const char **ppFormatsAndArgs);
	//
	int StringParse(const char *pStr, const char *pFormat, ...);

	// Fill memory range with zeros
	void MemZero(void *pDest, int Size);
	// Fill memory range with the specified byte value
	void MemFill(void *pDest, int Size, uint8 Pattern);
	// Copy memory range from pSrc to pDest
	void MemCopy(void *pDest, const void *pSrc, int Size);
	// Compares two memory ranges
	bool MemEqual(void *pPtr0, const void *pPtr1, int Size);

	// Returns the local time in seconds since 1970
	int64 GetLocalTime();
	// Returns a unique global 64-bit identifier
	uint64 GenerateGUID();
	// Converts a 64-bit GUID to a string
	CString GetStringFromGUID(uint64 GUID);

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SqrtInvFast
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	inline fp32 SqrtInvFast(fp32 x)
	{
		fp32 xhalf = 0.5f*x;
		int i = *(int*)&x;
		i = 0x5f3759df - (i>>1);
		x = *(fp32*)&i;
		return x*(1.5f - xhalf*x*x);
	}
}

#endif
