// ----------------------------------------------------------------
// File: base.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Macro for declaring pure virtual functions
#define pure									= 0
// Returns the value of a single bit
#define F_BIT(i)								(1u << (i))
// Returns bytes * 1024
#define F_KIBIBYTES(Bytes)						(uint64{Bytes} << 10ull)
// Returns bytes * 1024 * 1024
#define F_MEBIBYTES(Bytes)						(uint64{Bytes} << 20ull)
// Returns the length of a static C array
#define F_ARRAY_LENGTH(a)						int(sizeof(a) / sizeof(*(a)))
// Concatenates two tokens after expanding macros
#define F_CONCAT(a, b)							F_CONCAT_IMPL(a, b)
#define F_CONCAT_IMPL(a, b)						a##b
// Converts a token to a string after expanding macros
#define F_TO_STRING2(x)							#x
#define F_TO_STRING(x)							F_TO_STRING2(x)
// Defines a four character constant
#define F_FOURCC(a,b,c,d)						uint32{(uint8{a} << 24u) | (uint8{b} << 16u) | (uint8{c} << 8u) | uint8{d}}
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
#	define F_RESTRICT							__restrict
#	define F_FUNCTION							__FUNCTION__
#	define F_PRAGMA_LOOP_NOVECTOR				__pragma(loop(no_vector))
#elif defined F_COMPILER_CLANG
#	define F_INLINE								inline __attribute__((always_inline))
#	define F_NOINLINE							__attribute__((noinline))
#	define F_RESTRICT							__restrict__
#	define F_FUNCTION							__func__
#	define F_PRAGMA_LOOP_NOVECTOR				_Pragma("clang loop vectorize(disable)")
#elif defined F_COMPILER_GCC
#	define F_INLINE								inline __attribute__((always_inline))
#	define F_NOINLINE							__attribute__((noinline))
#	define F_RESTRICT							__restrict__
#	define F_FUNCTION							__func__
#	define F_PRAGMA_LOOP_NOVECTOR				// ?
#else
#	error "Unsupported compiler"
#endif

// Includes
#include "cpu/datatypes.h"
#include "cpu/cpu.h"
#include "debug/debug.h"
#include "memory/memory.h"
#include "globalfunctions.h"
#include "log/log.h"

#define F_FRAMEWORK_INCLUDED
