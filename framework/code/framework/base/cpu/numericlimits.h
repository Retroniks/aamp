// ----------------------------------------------------------------
// File: numericlimits.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <bit>
#include <cfloat>
#include "datatypes.h"

// ----------------------------------------------------------------
// Class:		FNumericLimits
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
class FNumericLimits
{
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int8>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int8>
{
public:
	// Returns the minimum representable value for int8
	static constexpr int8 GetMin() { return -int8{ 0x7F } - 1; }
	// Returns the maximum representable value for int8
	static constexpr int8 GetMax() { return int8{ 0x7F }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int16>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int16>
{
public:
	// Returns the minimum representable value for int16
	static constexpr int16 GetMin() { return -int16{ 0x7FFF } - 1; }
	// Returns the maximum representable value for int16
	static constexpr int16 GetMax() { return int16{ 0x7FFF }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int32>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int32>
{
public:
	// Returns the minimum representable value for int32
	static constexpr int32 GetMin() { return -int32{ 0x7FFFFFFF } - 1; }
	// Returns the maximum representable value for int32
	static constexpr int32 GetMax() { return int32{ 0x7FFFFFFF }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int64>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int64>
{
public:
	// Returns the minimum representable value for int64
	static constexpr int64 GetMin() { return -int64{ 0x7FFFFFFFFFFFFFFFll } - 1; }
	// Returns the maximum representable value for int64
	static constexpr int64 GetMax() { return int64{ 0x7FFFFFFFFFFFFFFFll }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<uint8>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<uint8>
{
public:
	// Returns the minimum representable value for uint8 (always 0)
	static constexpr uint8 GetMin() { return uint8{ 0 }; }
	// Returns the maximum representable value for uint8
	static constexpr uint8 GetMax() { return uint8{ 0xFFu }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<uint16>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<uint16>
{
public:
	// Returns the minimum representable value for uint16 (always 0)
	static constexpr uint16 GetMin() { return uint16{ 0 }; }
	// Returns the maximum representable value for uint16
	static constexpr uint16 GetMax() { return uint16{ 0xFFFFu }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<uint32>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<uint32>
{
public:
	// Returns the minimum representable value for uint32 (always 0)
	static constexpr uint32 GetMin() { return uint32{ 0 }; }
	// Returns the maximum representable value for uint32
	static constexpr uint32 GetMax() { return uint32{ 0xFFFFFFFFu }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<uint64>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<uint64>
{
public:
	// Returns the minimum representable value for uint64 (always 0)
	static constexpr uint64 GetMin() { return uint64{ 0 }; }
	// Returns the maximum representable value for uint64
	static constexpr uint64 GetMax() { return uint64{ 0xFFFFFFFFFFFFFFFFull }; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<float32>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<float32>
{
public:
	// Returns the minimum representable value for float32 (negative max)
	static constexpr float32 GetMin() { return -FLT_MAX; }
	// Returns the maximum representable value for float32
	static constexpr float32 GetMax() { return FLT_MAX; }
	// Returns the smallest positive normalized value for float32
	static constexpr float32 GetPosMin() { return FLT_MIN; }
	// Returns the machine epsilon for float32 (smallest value where 1.0 + epsilon != 1.0)
	static constexpr float32 GetEpsilon() { return FLT_EPSILON; }
	// Returns epsilon * 10 for normal tolerance comparisons
	static constexpr float32 GetEpsilonNormal() { return FLT_EPSILON * 10.0f; }
	// Returns epsilon * 100 for relaxed tolerance comparisons
	static constexpr float32 GetEpsilonRelaxed() { return FLT_EPSILON * 100.0f; }
	// Returns epsilon * 1000 for loose tolerance comparisons
	static constexpr float32 GetEpsilonLoose() { return FLT_EPSILON * 1000.0f; }
	// Returns positive infinity for float32
	static constexpr float32 GetInf() { return std::bit_cast<float32>(uint32{ 0x7F800000 }); }
	// Returns negative infinity for float32
	static constexpr float32 GetNegInf() { return std::bit_cast<float32>(uint32{ 0xFF800000 }); }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<float64>
// Description:	N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<float64>
{
public:
	// Returns the minimum representable value for float64 (negative max)
	static constexpr float64 GetMin() { return -DBL_MAX; }
	// Returns the maximum representable value for float64
	static constexpr float64 GetMax() { return DBL_MAX; }
	// Returns the smallest positive normalized value for float64
	static constexpr float64 GetPosMin() { return DBL_MIN; }
	// Returns the machine epsilon for float64 (smallest value where 1.0 + epsilon != 1.0)
	static constexpr float64 GetEpsilon() { return DBL_EPSILON; }
	// Returns epsilon * 10 for normal tolerance comparisons
	static constexpr float64 GetEpsilonNormal() { return DBL_EPSILON * 10.0; }
	// Returns epsilon * 100 for relaxed tolerance comparisons
	static constexpr float64 GetEpsilonRelaxed() { return DBL_EPSILON * 100.0; }
	// Returns epsilon * 1000 for loose tolerance comparisons
	static constexpr float64 GetEpsilonLoose() { return DBL_EPSILON * 1000.0; }
	// Returns positive infinity for float64
	static constexpr float64 GetInf() { return std::bit_cast<float64>(uint64{ 0x7FF0000000000000 }); }
	// Returns negative infinity for float64
	static constexpr float64 GetNegInf() { return std::bit_cast<float64>(uint64{ 0xFFF0000000000000 }); }
};
