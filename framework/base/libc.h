// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: libc.h
// Desc: Contains basic libc abstraction
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_LIBC_H
#define FRAMEWORK_LIBC_H

#include "base.h"

class FString;

// ----------------------------------------------------------------
// Basic 

// Absolute value
int FAbs(int);
// Absolute value
fp32 FAbs(fp32);
// Absolute value
fp64 FAbs(fp64);
// Returns the sign
fp32 FSign(fp32);
// Returns the sign
fp64 FSign(fp64);

// ----------------------------------------------------------------
// Truncate, round, floor, ceil etc

// Fraction
fp32 FFrac(fp32);
// Fraction
fp64 FFrac(fp64);
// Ceil of a float value
fp32 FCeil(fp32);
// Ceil
fp64 FCeil(fp64);
// Floor
fp32 FFloor(fp32);
// Floor
fp64 FFloor(fp64);
// Round to nearest integral value
fp32 FRound(fp32);
// Round to nearest integral value
fp64 FRound(fp64);
// Truncate to integer
int FTrunci(fp32);
// Truncate to integer
int FTrunci(fp64);
// Round to nearest integer
int FRoundi(fp32);
// Round to nearest integer
int FRoundi(fp64);
// Round to the smallest power-of-two that is greater than the specified value
uint32 FRoundNextPow2(uint32);


// ----------------------------------------------------------------
// Trigonometry

// Sinus of radians
fp32 FSin(fp32);
// Cosinus of radians
fp32 FCos(fp32);
// Tangent of radians
fp32 FTan(fp32);
// Cotangent of radians
fp32 FCot(fp32);
// Arc sinus
fp32 FArcSin(fp32);
// Arc cosinus
fp32 FArcCos(fp32);
// Arc tangens
fp32 FArcTan(fp32);
// Arc tangens
fp32 FArcTan2(fp32, fp32);

// Power of
fp32 FPow(fp32, fp32);
// Square root
fp32 FSqrt(fp32);
// Square root
fp64 FSqrt(fp64);
// 1 / square root
fp32 FSqrtInv(fp32);
// 1 / square root
fp64 FSqrtInv(fp64);
// 1 / square root approximation
fp32 FSqrtInvFast(fp32);
// Log 2
fp32 FLog2(fp32);
// Log 10
fp32 FLog10(fp32);
// Returns true if the specified integer is a power of two
bool FIsPow2(int);

// Returns true if input is any printable character other than a space
bool FIsGraph(int Char);
// Returns true if input is a alphabetic character
bool FIsAlpha(char Char);
// Returns true if inputis a numeric character
bool FIsNumeric(char Char);
// Converts parameter c to its uppercase equivalent
char FToUpper(char Char);
// Converts parameter c to its lowercase equivalent
char FToLower(char Char);

// ----------------------------------------------------------------
// C-string functions

// Copy c-string from pSrc to pDest
void FCStringCopy(char* pDest, const char* pSrc, int BufferSize);
// Concatenate c-string pStc to pDest
void FCStringConcat(char* pDest, const char* pSrc, int BufferSize);
//
int FCStringFind(const char* pStr, char ToFind);
//
int FCStringFind(const char* pStr, const char* pToFind);
//
int FCStringLength(const char* pSrc);
//
int FCStringCompare(const char* pStr0, const char* pStr1);
//
int FCStringCompare(const char* pStr0, const char* pStr1, int Max);
//
int FCStringToInt(const char* pStr);
//
fp32 FCStringToFloat(const char* pStr);
//
int FCStringParse(const char* pStr, const char* pFormat, ...);
//
char* FCStringFormat(char* pDest, int BufferSize, const char* pFormat, ...);
//
char* FCStringFormatPtr(char* pDest, int BufferSize, const char** ppFormatsAndArgs);

// Fill memory range with zeros
void FMemZero(void* pDest, int Size);
// Fill memory range with the specified byte value
void FMemFill(void* pDest, int Size, uint8 Pattern);
// Copy memory range from pSrc to pDest
void FMemCopy(void* pDest, const void* pSrc, int Size);
// Compares two memory ranges
bool FMemEqual(void* pPtr0, const void* pPtr1, int Size);

// Returns the local time in seconds since 1970
int64 FGetLocalTime();
// Returns a unique global 64-bit identifier
uint64 FGenerateGUID();
// Converts a 64-bit GUID to a string
FString FGetStringFromGUID(uint64 GUID);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSqrtInvFast
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
inline fp32 FSqrtInvFast(fp32 x)
{
	fp32 xhalf = 0.5f*x;
	int i = *(int*)&x;
	i = 0x5f3759df - (i>>1);
	x = *(fp32*)&i;
	return x*(1.5f - xhalf*x*x);
}

#endif
