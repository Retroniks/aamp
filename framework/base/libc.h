// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: libc.h
// Desc: Contains basic libc abstraction
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <stdarg.h>
#include "base.h"

// ----------------------------------------------------------------
// Basic 

// Absolute value
int FAbs(int);
// Absolute value
fp32 FAbs(fp32);
// Absolute value
fp64 FAbs(fp64);
// Returns the sign
inline int FSign(int x) { return x >= 0 ? 1 : -1; }
// Returns the sign
fp32 FSign(fp32);
// Returns the sign
fp64 FSign(fp64);

// ----------------------------------------------------------------
// Truncate, round, floor, ceil etc

// Fraction
fp32 FFrac(fp32, fp32* pIntegerPart = nullptr);
// Fraction
fp64 FFrac(fp64, fp64* pIntegerPart = nullptr);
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
// Round to nearest integer
int FRoundInt(fp32);
// Round to nearest integer
int FRoundInt(fp64);
// Round to the smallest power-of-two that is greater than the specified value
uint32 FRoundNextPow2(uint32);

// ----------------------------------------------------------------
// Trigonometry

// Returns the sine of an angle of x radians
fp32 FSin(fp32);
// Returns the sine of an angle of x radians
fp64 FSin(fp64);

// Returns the cosine of an angle of x radians
fp32 FCos(fp32);
// Returns the cosine of an angle of x radians
fp64 FCos(fp64);

// Returns the tangent of an angle of x radians
fp32 FTan(fp32);
// Returns the tangent of an angle of x radians
fp64 FTan(fp64);

// Returns the cotangent of an angle of x radians
fp32 FCot(fp32);
// Returns the cotangent of an angle of x radians
fp64 FCot(fp64);

// Returns the principal value of the arc sine of x, expressed in radians
fp32 FArcSin(fp32);
// Returns the principal value of the arc sine of x, expressed in radians
fp64 FArcSin(fp64);

// Returns the principal value of the arc cosine of x, expressed in radians
fp32 FArcCos(fp32);
// Returns the principal value of the arc cosine of x, expressed in radians
fp64 FArcCos(fp64);

// Returns the principal value of the arc tangent of x, expressed in radians
fp32 FArcTan(fp32);
// Returns the principal value of the arc tangent of x, expressed in radians
fp64 FArcTan(fp64);

// Returns the principal value of the arc tangent of y/x, expressed in radians
fp32 FArcTan2(fp32, fp32);
// Returns the principal value of the arc tangent of y/x, expressed in radians
fp64 FArcTan2(fp64, fp64);

// e^x
fp32 FExp(fp32);
fp64 FExp(fp64);
// Power of
fp32 FPow(fp32, fp32);
fp64 FPow(fp64, fp64);
// Square
template <typename T> F_FORCEINLINE T FSquare(T v) { return v*v; }
// Square root
fp32 FSquareRoot(fp32);
fp64 FSquareRoot(fp64);
// 1 / square root
fp32 FSquareRootRcp(fp32);
fp64 FSquareRootRcp(fp64);
// Log 2
fp32 FLog2(fp32);
fp64 FLog2(fp64);
uint32 FLog2(uint32);
// Log 10
fp32 FLog10(fp32);
fp64 FLog10(fp64);
// Returns true if the specified integer is a power of two
bool FIsPow2(int);
// Floating-point modulo
fp32 FModulo(fp32 x, fp32 y);
fp64 FModulo(fp64 x, fp64 y);

// Returns true if the parameter is any printable character other than a space
bool FIsGraph(int Char);
// Returns true if the parameter is a alphabetic character
bool FIsAlpha(int Char);
// Returns true if the parameter is a numeric character
bool FIsNumeric(int Char);
// Returns true if the parameter is an uppercase alphabetic letter
bool FIsUpper(int Char);
// Returns true if the parameter is an lowercase alphabetic letter
bool FIsLower(int Char);
// Converts parameter c to its uppercase equivalent
char FToUpper(int Char);
// Converts parameter c to its lowercase equivalent
char FToLower(int Char);

// ----------------------------------------------------------------
// C-string functions

// Copy c-string from pSrc to pDest
void FStrCopy(char* pDest, const char* pSrc, int BufferSize);
// Concatenate c-string pStc to pDest
void FStrConcat(char* pDest, const char* pSrc, int BufferSize);
// Returns the position of the specified character if found, otherwise -1
int FStrFind(const char* pStr, char ToFind);
// Returns the position of the specified sub-string if found, otherwise -1
int FStrFind(const char* pStr, const char* pToFind);
// Returns the length of the string
int FStrLength(const char* pSrc);
// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
int FStrCompare(const char* pStr0, const char* pStr1);
// Returns an integral value indicating the relationship between the strings where 0 mean equal (see strcmp)
int FStrCompare(const char* pStr0, const char* pStr1, int Max);
// Parses the string as a number, which is returned as an int value
int FStrToInt(const char* pStr);
// Parses the string as a number, which is returned as an int value
fp32 FStrToFloat(const char* pStr);
// Reads data from the specified string and stores it according to the parameter format into the locations given by the additional arguments
int FStrParse(const char* pStr, const char* pFormat, ...);
// Reads data from the specified string and stores it according to the parameter format into the locations given by the additional arguments
int FStrParseArgList(const char* pStr, const char* pFormat, va_list ArgList);
// Writes into the specified string consisting on a sequence of data formatted as the format argument specifies
char* FStrFormat(char* pDest, int BufferSize, const char* pFormat, ...);
// Writes into the specified string consisting on a sequence of data formatted as the format argument specifies
char* FStrFormatArgList(char* pDest, int BufferSize, const char* pFormat, va_list ArgList);

// Fill memory range with zeros
void FMemZero(void* pDest, int Size);
// Fill memory range with zeros
template <typename T> void FMemZero(T& rDest) { FMemZero(&rDest, sizeof(T)); }
// Fill memory range with the specified byte value
void FMemFill(void* pDest, int Size, uint8 Pattern);
// Fill memory range with the specified byte value
template <typename T> void FMemFill(T* pDest, uint8 Pattern) { FMemFill(pDest, sizeof(T), Pattern); }
// Copy memory range from pSrc to pDest
void FMemCopy(void* pDest, const void* pSrc, int Size);
// Compares two memory ranges
bool FMemEqual(void* pPtr0, const void* pPtr1, int Size);

// Returns the local time in seconds since 1970
int64 FTimeGetLocalTime();
