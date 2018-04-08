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
public:
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int8>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int8>
{
public:
	static int8 GetMin() { return F_INT8_MIN; }
	static int8 GetMax() { return F_INT8_MAX; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int16>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int16>
{
public:
	static int16 GetMin() { return F_INT16_MIN; }
	static int16 GetMax() { return F_INT16_MAX; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<int32>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<int32>
{
public:
	static int32 GetMin() { return F_INT32_MIN; }
	static int32 GetMax() { return F_INT32_MAX; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<fp32>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<fp32>
{
public:
	static fp32 GetMin() { return -F_FP32_PMAX; }
	static fp32 GetMax() { return F_FP32_PMAX; }
	static fp32 GetPosMin() { return F_FP32_PMIN; }
	static fp32 GetEpsilon() { return F_FP32_EPSILON; }
};

// ----------------------------------------------------------------
// Class:		FNumericLimits<fp64>
// Description: N/A
// ----------------------------------------------------------------
template <>
class FNumericLimits<fp64>
{
public:
	static fp64 GetMin() { return -F_FP64_PMAX; }
	static fp64 GetMax() { return F_FP64_PMAX; }
	static fp64 GetPosMin() { return F_FP64_PMIN; }
	static fp64 GetEpsilon() { return F_FP64_EPSILON; }
};
