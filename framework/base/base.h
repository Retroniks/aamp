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
typedef unsigned int							size_t;		// STD C++ type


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
const int64		INT64_MIN						= (int64)0x8000000000000000;
const int64		INT64_MAX						= (int64)0x7FFFFFFFFFFFFFFF;

const uint8		UINT8_MAX						= 0xFF;
const uint16	UINT16_MAX						= 0xFFFF;
const uint32	UINT32_MAX						= 0xFFFFFFFF;
const uint64	UINT64_MAX						= 0xFFFFFFFFFFFFFFFF;


// ----------------------------------------------------------------
// Macros and defines
#define pure									= 0
#define F_BIT(i)								(1 << (i))
#define F_TRACE									NFramework::OS_TraceMessage
#define F_TRACEALWAYS							NFramework::OS_TraceMessage
#define F_SAFEDELETE(p)							{ delete p; p = 0x0; }
#define F_SAFEARRAYDELETE(p)					{ delete [] p; p = 0x0; }
#define F_DECLARE_CLASS0(Class)					class Class;
#define F_DECLARE_CLASS1(N0, Class)				namespace N0 { class Class; }
#define F_DECLARE_CLASS2(N0, N1, Class)			namespace N0 { namespace N1 { class Class; } }
#define F_DECLARE_CLASS3(N0, N1, N2, Class)		namespace N0 { namespace N1 { namespace N2 { class Class; } } }

// Compiler specifics
#ifdef D_CONF_DEBUG
#	define F_FORCEINLINE
#else
#	if defined D_COMPILER_GCC
#		define F_FORCEINLINE					__attribute__((always_inline))
#	elif defined D_COMPILER_CL
#		define F_FORCEINLINE					__forceinline
#	else
#		define F_FORCEINLINE					inline
#	endif
#endif

#if defined D_COMPILER_GCC
#	define F_ALIGN(Align)						__attribute__ ((aligned (_Align)))
#	define F_RESTRICT							__restrict__
#elif defined D_COMPILER_CL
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

namespace NFramework
{
	void OS_TraceMessage(const char *pFmt, ...);
}

// ----------------------------------------------------------------
// Classes
class CCopyProtect
{
public:
	CCopyProtect() { } // gcc whine

private:
	CCopyProtect(const CCopyProtect &) { }
	void operator = (const CCopyProtect &) { }
};


// ----------------------------------------------------------------
// Standard includes
#define FRAMEWORK_BASEINCLUDE
#include "memorymanager.h"
#include "debugutil.h"
#include "profiler.h"
#undef FRAMEWORK_BASEINCLUDE

#endif
