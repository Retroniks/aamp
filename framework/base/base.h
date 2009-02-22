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
typedef signed char             				int8;
typedef signed short int        				int16;
typedef signed int              				int32;
typedef signed long long int    				int64;
typedef unsigned int            				uint;
typedef unsigned char           				uint8;
typedef unsigned short int      				uint16;
typedef unsigned int            				uint32;
typedef unsigned long long int  				uint64;
typedef unsigned int 							pint;
typedef unsigned int 							puint;
typedef float									fp32;
typedef double									fp64;
typedef unsigned int							size_t;


//
// Global constants
//
const fp32 FW_PI								= 3.14159265f;
const fp32 FW_PI2								= 2 * FW_PI;
const fp32 FW_PIHALF							= 0.5f * FW_PI;


//
// Macros and defines
//
#define pure									= 0
#define FW_BIT(i)								(1 << (i))
#define FW_SAFEDELETE(p)						{ delete p; p = 0x0; }
#define FW_SAFEARRAYDELETE(p)					{ delete [] p; p = 0x0; }
#define FW_REFERENCE_SYMBOL(Symbol)				extern void Reference_##Symbol(); struct SReference_##Symbol { SReference_##Symbol() { Reference_##Symbol(); } } g_Reference_##Symbol;
#define FW_PROTOTYPE_CLASS0(Class)				class Class;
#define FW_PROTOTYPE_CLASS1(N0, Class)			namespace N0 { class Class; }
#define FW_PROTOTYPE_CLASS2(N0, N1, Class)		namespace N0 { namespace N1 { class Class; } }
#define FW_PROTOTYPE_CLASS3(N0, N1, N2, Class)	namespace N0 { namespace N1 { namespace N2 { class Class; } } }

// Compiler specifics
#ifdef CONF_DEBUG
	#define FW_FORCEINLINE
#else
	#if defined COMPILER_GCC
		#define FW_FORCEINLINE					__attribute__((always_inline))
	#elif defined COMPILER_CL
		#define FW_FORCEINLINE					__forceinline
	#else
		#define FW_FORCEINLINE					inline
	#endif
#endif


//
// Common functions
//
template <typename T0, typename T1> FW_FORCEINLINE T0 Min(const T0& rValue1, const T1& rValue2)
{ return (rValue1 < rValue2 ? rValue1 : rValue2); }

template <typename T0, typename T1> FW_FORCEINLINE T0 Max(const T0& rValue1, const T1& rValue2)
{ return (rValue1 > rValue2 ? rValue1 : rValue2); }

template <typename T0, typename T1, typename T2> FW_FORCEINLINE T0 Clamp(T0 Value, T1 Min, T2 Max)
{ return Value < Min ? Min : (Value > Max ? Max : Value); }

template <typename T> FW_FORCEINLINE T Saturate(T Value)
{ return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }

template <typename T> FW_FORCEINLINE bool IsBitSet(T Value, int BitNumber)
{ return (Value & (1l << BitNumber)) != 0; }

template <typename T> FW_FORCEINLINE void SetBit(T &Value, int BitNumber)
{ Value |= (1l << BitNumber); }

template <typename T> FW_FORCEINLINE void ClearBit(T &Value, int BitNumber)
{ Value &= ~(1l << BitNumber); }


//
// Dependencies
//
#define FRAMEWORK_BASE_INCLUDE
#include "memorymanager.h"
#include "debugutil.h"
#include "profiler.h"
#undef FRAMEWORK_BASE_INCLUDE

#endif
