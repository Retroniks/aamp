// ----------------------------------------------------------------
// File: datatypes.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <cfloat>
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

// Limits
// TODO: Move this or replace with FNumericLimits / std::numeric_limits
#include <bit>
inline constexpr fp32 		F_FP32_PMIN{ FLT_MIN };
inline constexpr fp32 		F_FP32_PMAX{ FLT_MAX };
inline constexpr fp32 		F_FP32_EPSILON{ FLT_EPSILON };
inline constexpr fp32		F_FP32_INF{ std::bit_cast<fp32>(uint32{0x7F800000}) };
inline constexpr fp32		F_FP32_NINF{ std::bit_cast<fp32>(uint32{0xFF800000}) };
inline constexpr fp64 		F_FP64_PMIN{ DBL_MIN };
inline constexpr fp64 		F_FP64_PMAX{ DBL_MAX };
inline constexpr fp64 		F_FP64_EPSILON{ DBL_EPSILON };
inline constexpr fp64		F_FP64_INF{ std::bit_cast<fp64>(uint64{0x7FF0000000000000}) };
inline constexpr fp64		F_FP64_NINF{ std::bit_cast<fp64>(uint64{0xFFF0000000000000}) };

inline constexpr int8		F_INT8_MIN{ -1 };
inline constexpr int8		F_INT8_MAX{ 0x7F };
inline constexpr int16		F_INT16_MIN{ -1 };
inline constexpr int16		F_INT16_MAX{ 0x7FFF };
inline constexpr int32		F_INT32_MIN{ -1 };
inline constexpr int32		F_INT32_MAX{ 0x7FFFFFFF };
inline constexpr int64		F_INT64_MIN{ -1 };
inline constexpr int64		F_INT64_MAX{ 0x7FFFFFFFFFFFFFFFll };

inline constexpr uint8		F_UINT8_MAX{ 0xFFu };
inline constexpr uint16		F_UINT16_MAX{ 0xFFFFu };
inline constexpr uint32		F_UINT32_MAX{ 0xFFFFFFFFu };
inline constexpr uint64		F_UINT64_MAX{ 0xFFFFFFFFFFFFFFFFull };
