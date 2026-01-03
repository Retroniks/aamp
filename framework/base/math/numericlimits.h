// ----------------------------------------------------------------
// File: numericlimits.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FNumericLimits
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FNumericLimits
{
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int8>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int8>
{
public:
	// Returns the minimum representable value for int8
	static constexpr int8 GetMin() { return F_INT8_MIN; }
	// Returns the maximum representable value for int8
	static constexpr int8 GetMax() { return F_INT8_MAX; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int16>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int16>
{
public:
	// Returns the minimum representable value for int16
	static constexpr int16 GetMin() { return F_INT16_MIN; }
	// Returns the maximum representable value for int16
	static constexpr int16 GetMax() { return F_INT16_MAX; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int32>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int32>
{
public:
	// Returns the minimum representable value for int32
	static constexpr int32 GetMin() { return F_INT32_MIN; }
	// Returns the maximum representable value for int32
	static constexpr int32 GetMax() { return F_INT32_MAX; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<fp32>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<fp32>
{
public:
	// Returns the minimum representable value for fp32 (negative max)
	static constexpr fp32 GetMin() { return -F_FP32_PMAX; }
	// Returns the maximum representable value for fp32
	static constexpr fp32 GetMax() { return F_FP32_PMAX; }
	// Returns the smallest positive normalized value for fp32
	static constexpr fp32 GetPosMin() { return F_FP32_PMIN; }
	// Returns the machine epsilon for fp32 (smallest value where 1.0 + epsilon != 1.0)
	static constexpr fp32 GetEpsilon() { return F_FP32_EPSILON; }
	// Returns epsilon * 10 for normal tolerance comparisons
	static constexpr fp32 GetEpsilonNormal() { return F_FP32_EPSILON * 10.0f; }
	// Returns epsilon * 100 for relaxed tolerance comparisons
	static constexpr fp32 GetEpsilonRelaxed() { return F_FP32_EPSILON * 100.0f; }
	// Returns epsilon * 1000 for loose tolerance comparisons
	static constexpr fp32 GetEpsilonLoose() { return F_FP32_EPSILON * 1000.0f; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<fp64>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<fp64>
{
public:
	// Returns the minimum representable value for fp64 (negative max)
	static constexpr fp64 GetMin() { return -F_FP64_PMAX; }
	// Returns the maximum representable value for fp64
	static constexpr fp64 GetMax() { return F_FP64_PMAX; }
	// Returns the smallest positive normalized value for fp64
	static constexpr fp64 GetPosMin() { return F_FP64_PMIN; }
	// Returns the machine epsilon for fp64 (smallest value where 1.0 + epsilon != 1.0)
	static constexpr fp64 GetEpsilon() { return F_FP64_EPSILON; }
	// Returns epsilon * 10 for normal tolerance comparisons
	static constexpr fp64 GetEpsilonNormal() { return F_FP64_EPSILON * 10.0; }
	// Returns epsilon * 100 for relaxed tolerance comparisons
	static constexpr fp64 GetEpsilonRelaxed() { return F_FP64_EPSILON * 100.0; }
	// Returns epsilon * 1000 for loose tolerance comparisons
	static constexpr fp64 GetEpsilonLoose() { return F_FP64_EPSILON * 1000.0; }
};
