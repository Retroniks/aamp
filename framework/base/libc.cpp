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
#include <framework/base/random/random.h>
#include <framework/base/containers/string.h>
#include "libc.h"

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

