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

	int			Abs(int);
	fp32		Abs(fp32);
	fp64		Abs(fp64);
	fp32		Sin(fp32);
	fp32		Cos(fp32);
	fp32		Tan(fp32);
	fp32		ArcSin(fp32);
	fp32		ArcCos(fp32);
	fp32		ArcTan(fp32);
	fp32		ArcTan2(fp32, fp32);
	fp32		Sqrt(fp32);
	fp32		Log2(fp32);
	fp32		Log10(fp32);
	fp32		Ceil(fp32);
	fp32		Floor(fp32);
	fp32		Round(fp32);

	void		StringCopy(char *pDest, const char *pSrc, int BufferSize);
	void		StringConcat(char *pDest, const char *pSrc, int BufferSize);
	bool		StringFind(const char *pStr, const char *pToFind);
	int			StringLength(const char *pSrc);
	int			StringCompare(const char *pStr0, const char *pStr1);
	int			StringCompare(const char *pStr0, const char *pStr1, int Max);
	int			StringGetInt(const char *pStr);
	fp32		StringGetFloat(const char *pStr);
	void		StringSetInt(char *pDest, int BufferSize, int v);
	void		StringSetFloat(char *pDest, int BufferSize, fp32 v);
	char*		StringFormat(char *pDest, int BufferSize, const char *pFormat, ...);
	char*		StringFormatPtr(char *pDest, int BufferSize, const char **ppFormatsAndArgs, ... /* just for gcc wine */);

	void		MemFill(void *pDest, uint8 Pattern, int Size);
	void		MemCopy(void *pDest, const void *pSrc, int Size);

	bool		IsNumeric(char Char);

	int64		GetLocalTime();
	uint64		GenerateGuid();
	CString		GetStringFromGuid(uint64 Guid);
}

#endif
