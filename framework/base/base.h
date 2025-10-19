// ----------------------------------------------------------------
// File: base.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Macro for declaring pure virtual functions
#define pure									= 0
// Returns the value of a single bit
#define F_BIT(i)								(1 << (i))
// Returns bytes * 1024
#define F_KIBIBYTES(Bytes)						((Bytes) << 10UL)
// Returns bytes * 1024 * 1024
#define F_MEBIBYTES(Bytes)						((Bytes) << 20UL)
// Returns the length of a static C array
#define F_STATICARRAYLENGTH(a)					int(sizeof(a) / sizeof(*(a)))
// Defines a four character constant
#define F_FOURCC(a,b,c,d)						(((a)<<24)|((b)<<16)|((c)<<8)|(d))
// Make the copy constructor and assignment operator private
#define F_DELETE_COPY_MOVE_ASSIGN(Class)		\
	Class(Class &&) = delete;					\
	Class(const Class &) = delete;				\
	void operator = (Class &&) = delete;		\
	void operator = (const Class &) = delete;

// Compiler specifics
#if defined F_COMPILER_CL
#	define F_INLINE								__forceinline
#	define F_NOINLINE							__declspec(noinline)
#	define F_ALIGN(Align)						__declspec(align(Align))
#	define F_RESTRICT							__restrict
#	define F_FUNCTION							__FUNCTION__
#	define F_PRAGMA_LOOP_NOVECTOR				__pragma(loop(no_vector))
#elif defined F_COMPILER_CLANG
#	define F_INLINE								inline __attribute__((always_inline))
#	define F_NOINLINE							__attribute__((noinline))
#	define F_ALIGN(Align)						__attribute__ ((aligned (Align)))
#	define F_RESTRICT							__restrict__
#	define F_FUNCTION							__func__
#	define F_PRAGMA_LOOP_NOVECTOR				_Pragma("clang loop vectorize(disable)")
#elif defined F_COMPILER_GCC
#	define F_INLINE								inline __attribute__((always_inline))
#	define F_NOINLINE							__attribute__((noinline))
#	define F_ALIGN(Align)						__attribute__ ((aligned (Align)))
#	define F_RESTRICT							__restrict__
#	define F_FUNCTION							__func__
#	define F_PRAGMA_LOOP_NOVECTOR				// ?
#else
#	error "Unsupported compiler"
#endif

// Includes
#include "cpu/cpu.h"

#ifndef FLT_MIN
#define FLT_MIN									1.175494351e-38F        /* min positive value */
#define FLT_MAX									3.402823466e+38F        /* max value */
#define FLT_EPSILON								1.192092896e-07F        /* smallest such that 1.0+FLT_EPSILON != 1.0 */
#define DBL_MIN									2.2250738585072014e-308 /* min positive value */
#define DBL_MAX									1.7976931348623158e+308 /* max value */
#define DBL_EPSILON								2.2204460492503131e-016 /* smallest such that 1.0+DBL_EPSILON != 1.0 */
#endif

// Global constants
const fp32 		F_FP32_PMIN						{ FLT_MIN };
const fp32 		F_FP32_PMAX						{ FLT_MAX };
const fp32 		F_FP32_EPSILON					{ FLT_EPSILON };
const fp32 		F_FP32_SMALL_NUMBER				{ 1e-4f };
const fp32		F_FP32_INF						{ (fp32)DBL_MAX };
const fp32		F_FP32_NINF						{ -(fp32)DBL_MAX };
const fp64 		F_FP64_PMIN						{ DBL_MIN };
const fp64 		F_FP64_PMAX						{ DBL_MAX };
const fp64 		F_FP64_EPSILON					{ DBL_EPSILON };

const int8		F_INT8_MIN						{ -1 };
const int8		F_INT8_MAX						{ 0x7F };
const int16		F_INT16_MIN						{ -1 };
const int16		F_INT16_MAX						{ 0x7FFF };
const int32		F_INT32_MIN						{ -1 };
const int32		F_INT32_MAX						{ 0x7FFFFFFF };
const int64		F_INT64_MIN						{ -1 };
const int64		F_INT64_MAX						{ 0x7FFFFFFFFFFFFFFFLL };

const uint8		F_UINT8_MAX						{ 0xFF };
const uint16	F_UINT16_MAX					{ 0xFFFF };
const uint32	F_UINT32_MAX					{ 0xFFFFFFFF };
const uint64	F_UINT64_MAX					{ 0xFFFFFFFFFFFFFFFFULL };

// Common includes
#include "debug/debug.h"
#include "memory/memorymanager.h"
#include "globalfunctions.h"
#include "log/log.h"

#define F_FRAMEWORK_INCLUDED
