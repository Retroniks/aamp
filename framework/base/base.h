// ----------------------------------------------------------------
// File: base.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BASE
#define FRAMEWORK_BASE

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

typedef unsigned int 			pint;
typedef unsigned int 			puint;

typedef float					fp32;
typedef double					fp64;

typedef unsigned int			size_t;


//
// Global constants
//
const fp32	FW_PI				= 3.14159265f;
const fp32	FW_PI2				= 2 * FW_PI;
const fp32	FW_PIHALF			= 0.5f * FW_PI;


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
{ return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }


//
// Macros and defines
//
#define pure							= 0
#define FW_BIT(i)						(1 << (i))
#define FW_SAFEDELETE(p)				{ delete p; p = 0x0; }
#define FW_SAFEARRAYDELETE(p)			{ delete [] p; p = 0x0; }
#define FW_REFERENCE_SYMBOL(Symbol)		extern void Reference_##Symbol(); struct SReference_##Symbol { SReference_##Symbol() { Reference_##Symbol(); } } g_Reference_##Symbol;

// Compiler specifics
#ifdef CONF_DEBUG
	#define FW_FORCEINLINE
#else
	#if defined COMPILER_GCC
		#define FW_FORCEINLINE			__attribute__((always_inline))
	#elif defined COMPILER_CL
		#define FW_FORCEINLINE			__forceinline
	#else
		#define FW_FORCEINLINE			inline
	#endif
#endif


//
// Dependencies
//
#include "debugutil.h"
#include "memorymanager.h"

#endif
