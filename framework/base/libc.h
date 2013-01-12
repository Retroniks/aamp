// ----------------------------------------------------------------
// File: libc.h
// Desc: Contains basic libc abstraction
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <stdarg.h>
#include "base.h"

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
