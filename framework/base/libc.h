// ----------------------------------------------------------------
// File: libc.h
// Desc: Contains basic libc abstraction
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <stdarg.h>
#include "base.h"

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
