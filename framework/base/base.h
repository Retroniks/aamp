// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: base.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASE
#define FRAMEWORK_BASE

#include <cfloat>

// ----------------------------------------------------------------
// Types
typedef signed char             				int8;
typedef signed short int        				int16;
typedef signed int              				int32;
typedef signed long long int    				int64;
typedef unsigned int            				uint;
typedef unsigned char           				uint8;
typedef unsigned short int      				uint16;
typedef unsigned int            				uint32;
typedef unsigned long long int  				uint64;
typedef unsigned int 							pint;		// Pointer-sized integer
typedef float									fp32;		// 32-bit floating point
typedef double									fp64;		// 64-bit floating point
#if defined F_PLATFORM_LINUX
typedef unsigned int							size_t;		// STD C++ type
#elif defined F_PLATFORM_OSX
typedef unsigned long							size_t;		// STD C++ type
#endif


// ----------------------------------------------------------------
// Global constants
const fp32 		FP32_PI							= 3.1415926535897932384626433832795f;
const fp32 		FP32_PI2						= 6.2831853071795864769252867665590f;
const fp32 		FP32_PIHALF						= 1.5707963267948966192313216916398f;
const fp64 		FP64_PI							= 3.1415926535897932384626433832795;
const fp64		FP64_PI2						= 6.2831853071795864769252867665590;
const fp64 		FP64_PIHALF						= 1.5707963267948966192313216916398;

const fp32 		FP32_MIN						= FLT_MIN;
const fp32 		FP32_MAX						= FLT_MAX;
const fp32 		FP32_EPSILON					= FLT_EPSILON;
const fp32		FP32_INF						= (fp32)DBL_MAX;
const fp32		FP32_NINF						= (fp32)-DBL_MAX;
const fp64 		FP64_MIN						= DBL_MIN;
const fp64 		FP64_MAX						= DBL_MAX;
const fp64 		FP64_EPSILON					= DBL_EPSILON;

const int8		INT8_MIN						= (int8)0x80;
const int8		INT8_MAX						= (int8)0x7F;
const int16		INT16_MIN						= (int16)0x8000;
const int16		INT16_MAX						= (int16)0x7FFF;
const int32		INT32_MIN						= (int32)0x80000000;
const int32		INT32_MAX						= (int32)0x7FFFFFFF;
const int64		INT64_MIN						= (int64)0x8000000000000000LL;
const int64		INT64_MAX						= (int64)0x7FFFFFFFFFFFFFFFLL;

const uint8		UINT8_MAX						= 0xFF;
const uint16	UINT16_MAX						= 0xFFFF;
const uint32	UINT32_MAX						= 0xFFFFFFFF;
const uint64	UINT64_MAX						= 0xFFFFFFFFFFFFFFFFLL;


// ----------------------------------------------------------------
// Macros and defines
#define pure									= 0
#define extends									: public
#define F_BIT(i)								(1 << (i))
#define F_TRACE									NFramework::Sys_Trace
#define F_TRACEALWAYS							NFramework::Sys_Trace
#define F_SAFEDELETE(p)							{ FDelete p; p = 0x0; }
#define F_SAFEARRAYDELETE(p)					{ FDelete [] p; p = 0x0; }
#define F_CLASS_FWDDECLARE0(Class)				class Class;
#define F_CLASS_FWDDECLARE1(N0, Class)			namespace N0 { class Class; }
#define F_CLASS_FWDDECLARE2(N0, N1, Class)		namespace N0 { namespace N1 { class Class; } }
#define F_CLASS_COPYPROTECT(Class)				private: Class(const Class &) { } void operator = (const Class &) { }

#ifdef NULL
#undef NULL // Use 0x0 instead
#endif

// Compiler specifics
#ifdef F_CONF_DEBUG
#	define F_FORCEINLINE
#else
#	if defined F_COMPILER_GCC
#		define F_FORCEINLINE					__attribute__((always_inline))
#	elif defined F_COMPILER_CL
#		define F_FORCEINLINE					__forceinline
#	else
#		define F_FORCEINLINE					inline
#	endif
#endif

#if defined F_COMPILER_GCC
#	define F_ALIGN(Align)						__attribute__ ((aligned (Align)))
#	define F_RESTRICT							__restrict__
#elif defined F_COMPILER_CL
#	define F_ALIGN(Align)						__declspec(align(Align))
#	define F_RESTRICT							__restrict
#else
#	error "Unsupported compiler"
#endif


// ----------------------------------------------------------------
// Common functions
template <typename T0, typename T1> F_FORCEINLINE T0 Min(const T0& rValue1, const T1& rValue2)
{ return (rValue1 < rValue2 ? rValue1 : rValue2); }

template <typename T0, typename T1> F_FORCEINLINE T0 Max(const T0& rValue1, const T1& rValue2)
{ return (rValue1 > rValue2 ? rValue1 : rValue2); }

template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 Clamp(T0 Value, T1 Min, T2 Max)
{ return Value < Min ? Min : (Value > Max ? Max : Value); }

template <typename T> F_FORCEINLINE T Saturate(T Value)
{ return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }

template <typename T> F_FORCEINLINE bool IsBitSet(T Value, int BitNumber)
{ return (Value & (1l << BitNumber)) != 0; }

template <typename T> F_FORCEINLINE void SetBit(T &Value, int BitNumber)
{ Value |= (1l << BitNumber); }

template <typename T> F_FORCEINLINE void ClearBit(T &Value, int BitNumber)
{ Value &= ~(1l << BitNumber); }

template <typename T> void Swap(T &a, T &b)
{ T c = a; a = b; b = c; }

namespace NFramework
{
	void Sys_Trace(const char *pFmt, ...);
}


// ----------------------------------------------------------------
// Standard includes
#define FRAMEWORK_BASEINCLUDE
#include "debugutil.h"
#include "memorymanager.h"
#include "profiler.h"
#undef FRAMEWORK_BASEINCLUDE

#endif
