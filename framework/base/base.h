// ----------------------------------------------------------------
// File: base.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BASE
#define FRAMEWORK_BASE

// Global constants
const float	Pi					= 3.14159265f;

//
// Types
//
typedef signed char             int8;
typedef signed short int        int16;
typedef signed int              int32;
typedef signed long long int    int64;

typedef unsigned int            uint;
typedef unsigned char           uint8;
typedef unsigned short int      uint16;
typedef unsigned int            uint32;
typedef unsigned long long int  uint64;

typedef float					fp32;
typedef double					fp64;

typedef unsigned int			size_t;

//
// Common functions
//
template<class T1, class T2> inline T1 Min(const T1& rValue1, const T2& rValue2)
{ return (rValue1 < rValue2 ? rValue1 : rValue2); }

template<class T1, class T2> inline T1 Max(const T1& rValue1, const T2& rValue2)
{ return (rValue1 > rValue2 ? rValue1 : rValue2); }

template<class T1, class T2, class T3> inline T1 Clamp(T1 Value, T2 Min, T3 Max)
{ return Value < Min ? Min : (Value > Max ? Max : Value); }

template<class T> inline T Saturate(T Value)
{ return Value < 0 ? 0 : (Value > 1 ? 1 : Value); }

//
// Macros and defines
//
#define pure							= 0
#define SafeDelete(p)					{ delete p; p = 0x0; }
#define SafeArrayDelete(p)				{ delete [] p; p = 0x0; }

#define FW_REFERENCE_SYMBOL(Symbol)		extern void Reference_##Symbol(); struct SReference_##Symbol { SReference_##Symbol() { Reference_##Symbol(); } } g_Reference_##Symbol;

//
// Dependencies
//
#include "debugutil.h"
#include "memorymanager.h"

#endif
