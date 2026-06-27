// ----------------------------------------------------------------
// File: datatypes.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <cstdint>

typedef std::int8_t			int8;			// Signed 8-bit integer
typedef std::int16_t		int16;			// Signed 16-bit integer
typedef std::int32_t		int32;			// Signed 32-bit integer
typedef std::int64_t		int64;			// Signed 64-bit integer
typedef std::uint8_t		uint8;			// Unsigned 8-bit integer
typedef std::uint16_t		uint16;			// Unsigned 16-bit integer
typedef std::uint32_t		uint32;			// Unsigned 32-bit integer
typedef std::uint64_t		uint64;			// Unsigned 64-bit integer

typedef std::intptr_t		pint;			// Pointer-sized signed integer (DEPRECATED, use intptr)
typedef std::intptr_t		intptr;			// Pointer-sized signed integer
typedef std::uintptr_t		puint;			// Pointer-sized unsigned integer (DEPRECATED, use uintptr)
typedef std::uintptr_t		uintptr;		// Pointer-sized unsigned integer

typedef int8				sint8;			// Signed 8-bit integer
typedef int16				sint16;			// Signed 16-bit integer
typedef int32				sint32;			// Signed 32-bit integer
typedef int64				sint64;			// Signed 64-bit integer

typedef unsigned int		uint;			// Unsigned integer (should be at least 32-bit)
typedef int					bint;			// Boolean integer (used for boolean values where bool cannot be used)
typedef int64				fint;			// Filesystem integer

typedef float				fp32;			// 32-bit floating point (DEPRECATED, use float32)
typedef float				float32;		// 32-bit floating point
typedef double				fp64;			// 64-bit floating point (DEPRECATED, use float64)
typedef double				float64;		// 64-bit floating point

typedef uint64				FThreadId;		// Thread ID
