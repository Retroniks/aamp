// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: base.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

// Macros and defines
#define pure									= 0
#define F_BIT(i)								(1 << (i))
#define F_SAFEDELETE(p)							{ FDelete p; p = 0x0; }
#define F_SAFEARRAYDELETE(p)					{ FDelete [] p; p = 0x0; }
#define F_CLASS_COPYPROTECT(Class)				private: Class(const Class &) { } void operator = (const Class &) { }

#define F_KILOBYTES(Bytes)						(Bytes << 10UL) // Actually kibibyte but kilobyte sounds better
#define F_MEGABYTES(Bytes)						(Bytes << 20UL) // Actually mebibyte but megabyte sounds better
#define F_STATICARRAYLENGTH(a)					(sizeof(a)/sizeof(*(a)))

// Compiler specifics
#if defined F_COMPILER_GCC
#	define F_FORCEINLINE						inline __attribute__((always_inline))
#	define F_NEVERINLINE						__attribute__((noinline))
#elif defined F_COMPILER_CL
#	define F_FORCEINLINE						__forceinline
#	define F_NEVERINLINE						__declspec(noinline)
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

#if defined F_COMPILER_CL
#	pragma warning(disable : 4018)				// signed/unsigned mismatch
#endif

// Includes
#include "cpu/cpu.h"
#include "debug/debug.h"

#define FLT_MIN         1.175494351e-38F        /* min positive value */
#define FLT_MAX         3.402823466e+38F        /* max value */
#define FLT_EPSILON     1.192092896e-07F        /* smallest such that 1.0+FLT_EPSILON != 1.0 */
#define DBL_MIN         2.2250738585072014e-308 /* min positive value */
#define DBL_MAX         1.7976931348623158e+308 /* max value */
#define DBL_EPSILON     2.2204460492503131e-016 /* smallest such that 1.0+DBL_EPSILON != 1.0 */

// Global constants
const fp32 		F_FP32_PI						= 3.1415926535897932384626433832795f;
const fp32 		F_FP32_PI2						= 6.2831853071795864769252867665590f;
const fp32 		F_FP32_PIHALF					= 1.5707963267948966192313216916398f;
const fp64 		F_FP64_PI						= 3.1415926535897932384626433832795;
const fp64		F_FP64_PI2						= 6.2831853071795864769252867665590;
const fp64 		F_FP64_PIHALF					= 1.5707963267948966192313216916398;

const fp32 		F_FP32_MIN						= FLT_MIN;
const fp32 		F_FP32_MAX						= FLT_MAX;
const fp32 		F_FP32_EPSILON					= FLT_EPSILON;
const fp32		F_FP32_INF						= (fp32)DBL_MAX;
const fp32		F_FP32_NINF						= (fp32)-DBL_MAX;
const fp64 		F_FP64_MIN						= DBL_MIN;
const fp64 		F_FP64_MAX						= DBL_MAX;
const fp64 		F_FP64_EPSILON					= DBL_EPSILON;

const int8		F_INT8_MIN						= (int8)0x80;
const int8		F_INT8_MAX						= (int8)0x7F;
const int16		F_INT16_MIN						= (int16)0x8000;
const int16		F_INT16_MAX						= (int16)0x7FFF;
const int32		F_INT32_MIN						= (int32)0x80000000;
const int32		F_INT32_MAX						= (int32)0x7FFFFFFF;
const int64		F_INT64_MIN						= (int64)0x8000000000000000LL;
const int64		F_INT64_MAX						= (int64)0x7FFFFFFFFFFFFFFFLL;

const uint8		F_UINT8_MAX						= 0xFF;
const uint16	F_UINT16_MAX					= 0xFFFF;
const uint32	F_UINT32_MAX					= 0xFFFFFFFF;
const uint64	F_UINT64_MAX					= 0xFFFFFFFFFFFFFFFFULL;

// ----------------------------------------------------------------
// Common functions
template <typename T0, typename T1> F_FORCEINLINE T0 FMin(T0 x, T1 y) { return (x <= y ? x : y); }
template <typename T0, typename T1> F_FORCEINLINE T0 FMax(T0 x, T1 y) { return (x >= y ? x : y); }
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FMin(T0 x, T1 y, T2 z) { return FMin(FMin(x, y), z); }
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FMax(T0 x, T1 y, T2 z) { return FMax(FMax(x, y), z); }
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FClamp(T0 Value, T1 Min, T2 Max) { return Value < Min ? Min : (Value > Max ? Max : Value); }
template <typename T> F_FORCEINLINE T FAlignUp(T Value, int Alignment) { return (Value + (Alignment-1)) & ~(Alignment-1); }
template <typename T> F_FORCEINLINE T FAlignDown(T Value, int Alignment) { return Value & ~(Alignment-1); }
template <typename T> F_FORCEINLINE T FSaturate(T Value) { return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }
template <typename T> F_FORCEINLINE void FSwap(T& a, T& b) { T c = a; a = b; b = c; }

void FTraceMessage(const char* pFormat, ...);

#ifdef F_CONFIG_DEBUG
#	define FTraceMessageDebugOnly FTraceMessage
#else
	inline void FTraceMessageDebugOnly(const char*, ...) { }
#endif

// Common includes
#include "memorymanager.h"
#include "debug/profiler.h"

#define F_FRAMEWORK_INCLUDED
