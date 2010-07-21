// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: base.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASE_H
#define FRAMEWORK_BASE_H

#include <cfloat>

// ----------------------------------------------------------------
// Macros and defines
#define pure									= 0
#define F_BIT(i)								(1 << (i))
#define F_SAFEDELETE(p)							{ FDelete p; p = 0x0; }
#define F_SAFEARRAYDELETE(p)					{ FDelete [] p; p = 0x0; }
#define F_CLASS_FWDDECLARE0(Class)				class Class;
#define F_CLASS_FWDDECLARE1(N0, Class)			namespace N0 { class Class; }
#define F_CLASS_FWDDECLARE2(N0, N1, Class)		namespace N0 { namespace N1 { class Class; } }
#define F_CLASS_COPYPROTECT(Class)				private: Class(const Class &) { } void operator = (const Class &) { }

#define F_KILOBYTES(Bytes)						(Bytes << 10) // Actually kibibyte but kilobyte sounds better
#define F_MEGABYTES(Bytes)						(Bytes << 20) // Actually mebibyte but megabyte sounds better

#ifdef NULL
#undef NULL // Use 0x0 instead
#endif

// Compiler specifics
#ifdef F_CONF_DEBUG__
#	define F_FORCEINLINE						inline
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

#if defined F_COMPILER_CL
#	pragma warning(disable : 4018)
#endif


// ----------------------------------------------------------------
// Types

// pint		- Pointer-sized unsigned integer
// bint		- Boolean integer
// fp32		- 32-bit floating point
// fp64		- 64-bit floating point

#if defined F_COMPILER_CL
typedef signed __int8             			int8;
typedef signed __int16			  			int16;
typedef signed __int32             			int32;
typedef signed __int64		    			int64;
typedef unsigned int            			uint;
typedef unsigned __int8           			uint8;
typedef unsigned __int16	      			uint16;
typedef unsigned __int32           			uint32;
typedef unsigned __int64		  			uint64;
typedef unsigned int 						pint;

//typedef F_ALIGN(4) volatile int32			int32_atomic;
//typedef F_ALIGN(4) volatile uint32		uint32_atomic;

#elif defined F_COMPILER_GCC
typedef signed int8_t             			int8;
typedef signed int16_t			  			int16;
typedef signed int32_t             			int32;
typedef signed int64_t		    			int64;
typedef unsigned int            			uint;
typedef unsigned int8_t           			uint8;
typedef unsigned int16_t      				uint16;
typedef unsigned int32_t           			uint32;
typedef unsigned int64_t	  				uint64;
typedef unsigned int 						pint;

//typedef F_ALIGN(4) int32 					int32_atomic;
//typedef F_ALIGN(4) uint32 				uint32_atomic;
#endif

typedef int									bint;
typedef float								fp32;
typedef double								fp64;

#if defined F_PLATFORM_LINUX
typedef unsigned int						size_t;		// STD C++ type
#elif defined F_PLATFORM_OSX
typedef unsigned long						size_t;		// STD C++ type
#endif


// ----------------------------------------------------------------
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
template <typename T0, typename T1> F_FORCEINLINE T0 FMin(const T0& x, const T1& y) { return (x <= y ? x : y); }
template <typename T0, typename T1> F_FORCEINLINE T0 FMax(const T0& x, const T1& y) { return (x >= y ? x : y); }
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FClamp(T0 Value, T1 Min, T2 Max) { return Value < Min ? Min : (Value > Max ? Max : Value); }
template <typename T> F_FORCEINLINE T FSaturate(T Value) { return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }
template <typename T> F_FORCEINLINE void FSwap(T& a, T& b) { T c = a; a = b; b = c; }

void FTraceMsg(const char* pFmt, ...);

// ----------------------------------------------------------------
// Standard includes
#define FRAMEWORK_BASEINCLUDE
#include "debugutil.h"
#include "memorymanager.h"
#include "profiler.h"
#undef FRAMEWORK_BASEINCLUDE

#endif
