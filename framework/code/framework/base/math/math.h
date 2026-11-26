// ----------------------------------------------------------------
// File: math.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <bit>
#include <cmath>
#include <framework/base/base.h>
#include <framework/base/cpu/numericlimits.h>
#include <framework/base/types/concepts.h>

// ----------------------------------------------------------------
// Namespace:	FMath
// Description:	N/A
// ----------------------------------------------------------------
namespace FMath
{
	template <typename T>
	struct Numbers
	{
		static constexpr T PI		= T(3.1415926535897932384626433832795);
		static constexpr T PI_RCP	= T(0.3183098861837906715377675267450);
		static constexpr T PI_TWO	= T(6.2831853071795864769252867665590);
		static constexpr T PI_HALF	= T(1.5707963267948966192313216916398);
	};

	// Absolute value
	F_INLINE int Abs(int x) { return std::abs(x); }
	// Absolute value
	F_INLINE float32 Abs(float32 x) { return std::abs(x); }
	// Absolute value
	F_INLINE float64 Abs(float64 x) { return std::abs(x); }
	// Returns the sign
	F_INLINE constexpr int Sign(int x) { return x >= 0 ? 1 : -1; }
	// Returns the sign
	F_INLINE constexpr float32 Sign(float32 x) { return x >= 0.0f ? 1.0f : -1.0f; }
	// Returns the sign
	F_INLINE constexpr float64 Sign(float64 x) { return x >= 0.0 ? 1.0 : -1.0; }
	// Returns true if sign bit is set
	F_INLINE bool SignBit(float32 x) { return std::signbit(x); }
	// Returns true if sign bit is set
	F_INLINE bool SignBit(float64 x) { return std::signbit(x); }
	// Copy sign from the second argument to the first
	F_INLINE float32 CopySign(float32 x, float32 s) { return std::copysign(x, s); }
	// Copy sign from the second argument to the first
	F_INLINE float64 CopySign(float64 x, float64 s) { return std::copysign(x, s); }
	// Truncate
	F_INLINE float32 Trunc(float32 x) { return std::trunc(x); }
	// Truncate
	F_INLINE float64 Trunc(float64 x) { return std::trunc(x); }
	// Fraction
	F_INLINE float32 Frac(float32 x) { return x - std::trunc(x); }
	// Fraction
	F_INLINE float64 Frac(float64 x) { return x - std::trunc(x); }
	// Ceil of a float value
	F_INLINE float32 Ceil(float32 x) { return std::ceil(x); }
	// Ceil
	F_INLINE float64 Ceil(float64 x) { return std::ceil(x); }
	// Floor
	F_INLINE float32 Floor(float32 x) { return std::floor(x); }
	// Floor
	F_INLINE float64 Floor(float64 x) { return std::floor(x); }
	// Round to nearest integral value, rounds halfway cases away from zero
	F_INLINE float32 Round(float32 x) { return std::round(x); }
	// Round to nearest integral value, rounds halfway cases away from zero
	F_INLINE float64 Round(float64 x) { return std::round(x); }
	// Round to nearest integral value, rounds halfway cases to even
	F_INLINE float32 RoundToNearestEven(float32 x) { return std::nearbyint(x); }
	// Round to nearest integral value, rounds halfway cases to even
	F_INLINE float64 RoundToNearestEven(float64 x) { return std::nearbyint(x); }
	// Round to nearest integer
	F_INLINE int32 RoundToInt32(float32 x) { return int32(std::round(x)); } // 2024-07-28 - std::lround() is 50x slower in VS2022 with AVX2
	// Round to nearest integer
	F_INLINE int32 RoundToInt32(float64 x) { return int32(std::round(x)); } // 2024-07-28 - std::lround() is 50x slower in VS2022 with AVX2
	// Round to nearest integer
	F_INLINE int64 RoundToInt64(float32 x) { return int64(std::round(x)); } // 2024-07-28 - std::llround() is 50x slower in VS2022 with AVX2
	// Round to nearest integer
	F_INLINE int64 RoundToInt64(float64 x) { return int64(std::round(x)); } // 2024-07-28 - std::llround() is 50x slower in VS2022 with AVX2

	// Returns 1 - fractional part
	template <typename T> F_INLINE T FracReverse(const T x) { return T(1.0) - FMath::Frac(x); }
	// Ceil to the next highest power of 2 for a 32-bit integer
	template <FConcept::Unsigned T> F_INLINE constexpr T CeilPowerOfTwo(T x) { return std::bit_ceil(x); }
	// Floor to the next lower power of 2 for a 32-bit integer
	template <FConcept::Unsigned T> F_INLINE constexpr T FloorPowerOfTwo(T x) { return std::bit_floor(x); }
	// Integer division rounded to nearest with halfway cases up
	template <FConcept::Integral T> F_INLINE constexpr T DivideRound(T Numerator, T Denominator) { return (Numerator + Denominator / 2) / Denominator; }
	// Integer division rounded up
	template <FConcept::Integral T> F_INLINE constexpr T DivideCeil(T Numerator, T Denominator) { return (Numerator + Denominator - 1) / Denominator; }

	// ----------------------------------------------------------------
	// Comparison

	// Returns true if the value is finite
	F_INLINE bool IsFinite(float32 Value) { return std::isfinite(Value); }
	// Returns true if the value is finite
	F_INLINE bool IsFinite(float64 Value) { return std::isfinite(Value); }
	// Returns true if the value is NaN
	F_INLINE bool IsNaN(float32 Value) { return std::isnan(Value); }
	// Returns true if the value is NaN
	F_INLINE bool IsNaN(float64 Value) { return std::isnan(Value); }
	// Returns true if the value is positive or negative infinity
	F_INLINE bool IsInf(float32 Value) { return std::isinf(Value); }
	// Returns true if the value is positive or negative infinity
	F_INLINE bool IsInf(float64 Value) { return std::isinf(Value); }

	// Returns true if the specific value is almost zero
	template <typename T> F_INLINE bool IsAlmostZero(T a, T Epsilon = FNumericLimits<T>::GetEpsilonNormal()) { return Abs(a) < Epsilon; }
	// Returns true the specified values are almost equal
	template <typename T> F_INLINE bool IsAlmostEqual(T a, T b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal()) { return Abs(a - b) < Epsilon; }

	// ----------------------------------------------------------------
	// Arithmetic

	// e^x
	F_INLINE float32 Exp(float32 x) { return std::exp(x); }
	// e^x
	F_INLINE float64 Exp(float64 x) { return std::exp(x); }
	// 2^x
	F_INLINE float32 Exp2(float32 x) { return std::exp2(x); }
	// 2^x
	F_INLINE float64 Exp2(float64 x) { return std::exp2(x); }
	// x^y
	F_INLINE float32 Pow(float32 b, float32 e) { return std::pow(b, e); }
	// x^y
	F_INLINE float64 Pow(float64 b, float64 e) { return std::pow(b, e); }
	// Square root
	F_INLINE float32 Sqrt(float32 x) { return std::sqrt(x); }
	// Square root
	F_INLINE float64 Sqrt(float64 x) { return std::sqrt(x); }
	// 1 / square root
	F_INLINE float32 SqrtRcp(float32 x) { return 1.0f / std::sqrt(x); }
	// 1 / square root
	F_INLINE float64 SqrtRcp(float64 x) { return 1.0 / std::sqrt(x); }
	// Natural logarithm
	F_INLINE float32 Log(float32 x) { return std::log(x); }
	// Natural logarithm
	F_INLINE float64 Log(float64 x) { return std::log(x); }
	// Base 2 logarithm
	F_INLINE float32 Log2(float32 x) { return std::log2(x); }
	// Base 2 logarithm
	F_INLINE float64 Log2(float64 x) { return std::log2(x); }
	// Base 2 logarithm
	F_INLINE uint32 Log2(uint32 x) { return FCpu::BitScanReverse32(x); }
	// Base 10 logarithm
	F_INLINE float32 Log10(float32 x) { return std::log10(x); }
	// Base 10 logarithm
	F_INLINE float64 Log10(float64 x) { return std::log10(x); }
	// Base 10 logarithm
	uint32 Log10(uint32 x);
	// Returns true if the specified integer is a power-of-two
	F_INLINE constexpr bool IsPowerOfTwo(int x) { return x && !(x & (x - 1)); }
	// Floating-point modulo
	F_INLINE float32 Modulo(float32 x, float32 y) { return std::fmod(x, y); }
	// Floating-point modulo
	F_INLINE float64 Modulo(float64 x, float64 y) { return std::fmod(x, y); }
	// 1/x
	template <typename T> F_INLINE constexpr T Rcp(T v) { return T(1) / v; }
	// Square
	template <typename T> F_INLINE constexpr T Square(T v) { return v * v; }

	// ----------------------------------------------------------------
	// Trigonometry

	// Returns both sine and cosine of x, expressed in radians
	void SinCos(float32, float32& rSin, float32& rCos);
	// Returns both sine and cosine of x, expressed in radians
	void SinCos(float64, float64& rSin, float64& rCos);

	// Returns the sine of x, expressed in radians
	F_INLINE float32 Sin(float32 x) { return std::sin(x); }
	// Returns the sine of x, expressed in radians
	F_INLINE float64 Sin(float64 x) { return std::sin(x); }

	// Returns the cosine of x, expressed in radians
	F_INLINE float32 Cos(float32 x) { return std::cos(x); }
	// Returns the cosine of x, expressed in radians
	F_INLINE float64 Cos(float64 x) { return std::cos(x); }

	// Returns the tangent of x, expressed in radians
	F_INLINE float32 Tan(float32 x) { return std::tan(x); }
	// Returns the tangent of x, expressed in radians
	F_INLINE float64 Tan(float64 x) { return std::tan(x); }

	// Returns the cotangent of x, expressed in radians
	F_INLINE float32 Cot(float32 x) { return 1.0f / std::tan(x); }
	// Returns the cotangent of x, expressed in radians
	F_INLINE float64 Cot(float64 x) { return 1.0f / std::tan(x); }

	// Returns the principal value of the arc sine of x, expressed in radians
	F_INLINE float32 ASin(float32 x) { return std::asin(x); }
	// Returns the principal value of the arc sine of x, expressed in radians
	F_INLINE float64 ASin(float64 x) { return std::asin(x); }

	// Returns the principal value of the arc cosine of x, expressed in radians
	F_INLINE float32 ACos(float32 x) { return std::acos(x); }
	// Returns the principal value of the arc cosine of x, expressed in radians
	F_INLINE float64 ACos(float64 x) { return std::acos(x); }

	// Returns the principal value of the arc tangent of x, expressed in radians
	F_INLINE float32 ATan(float32 x) { return std::atan(x); }
	// Returns the principal value of the arc tangent of x, expressed in radians
	F_INLINE float64 ATan(float64 x) { return std::atan(x); }

	// Returns the principal value of the arc tangent of y/x, expressed in radians
	F_INLINE float32 ATan2(float32 x, float32 y) { return std::atan2(y, x); }
	// Returns the principal value of the arc tangent of y/x, expressed in radians
	F_INLINE float64 ATan2(float64 x, float64 y) { return std::atan2(y, x); }

	// Degrees to radians
	template <typename T> F_INLINE constexpr T DegToRad(T Deg) { return Deg * T(0.01745329251); }
	// Radians to degrees
	template <typename T> F_INLINE constexpr T RadToDeg(T Rad) { return Rad * T(57.29577951); }

	// ----------------------------------------------------------------
	// Interpolation

	// Linear interpolation
	template <typename T1, typename T2> constexpr T1 Lerp(const T1& a, const T1& b, T2 t);

	// Returns 1 if the Value parameter is greater than or equal to the Edge parameter, otherwise 0
	template <typename T> constexpr T Step(T Edge, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a Sin curve between 0 and 1 is used
	template <typename T> T SinStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a boing-like curve is used. This curve goes beyond 1
	template <typename T> T BoingStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a smooth Hermite curve between 0 and 1 is used
	template <typename T> constexpr T SmoothStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values Ken Perlins improved smooth step function is used which has zero 1st and 2nd order derivatives at x=0 and x=1
	template <typename T> constexpr T SmootherStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. TBA
	template <typename T> constexpr T EaseStep(T Min, T Max, T Value, T EaseIn, T EaseOut);
	// Returns 0 for values less than Min and 1 for values greater than Max. TBA
	template <typename T> constexpr T EaserStep(T Min, T Max, T Value, T EaseIn, T EaseOut);
};

// ----------------------------------------------------------------
// Function:	SinCos
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void FMath::SinCos(float32 x, float32& rSin, float32& rCos)
{
	rSin = std::sin(x);
	rCos = std::cos(x);
}

// ----------------------------------------------------------------
// Function:	SinCos
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void FMath::SinCos(float64 x, float64& rSin, float64& rCos)
{
	rSin = std::sin(x);
	rCos = std::cos(x);
}

// ----------------------------------------------------------------
// Function:	Lerp
// Description:	Linear interpolation
// ----------------------------------------------------------------
template <typename T1, typename T2>
F_INLINE constexpr T1 FMath::Lerp(const T1& a, const T1& b, T2 t)
{
	return T1(a + t * (b - a));
}

// ----------------------------------------------------------------
// Function:	Step
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FMath::Step(T Edge, T Value)
{
	return Value >= Edge ? T(1) : T(0);
}

// ----------------------------------------------------------------
// Function:	SinStep
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FMath::SinStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T x = (Value - Min) / (Max - Min);
	return Sin(FMath::Numbers<T>::PI_HALF * x);
}

// ----------------------------------------------------------------
// Function:	BoingStep
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FMath::BoingStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T x = (Value - Min) / (Max - Min);
	return (Sin(x * FMath::Numbers<T>::PI * ((T)0.2 + (T)2.5 * x * x * x)) * Pow((T)1 - x, (T)2.2) + x) * ((T)1 + ((T)1.2 * ((T)1 - x)));
}

// ----------------------------------------------------------------
// Function:	SmoothStep
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FMath::SmoothStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T x = (Value - Min) / (Max - Min);
	return x * x * (T(3) - x - x);
}

// ----------------------------------------------------------------
// Function:	SmootherStep
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FMath::SmootherStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T x = (Value - Min) / (Max - Min);
	return x * x * x * (x * (x * 6 - 15) + 10);
}

// ----------------------------------------------------------------
// Function:	EaseStep
// Description:	2nd degree function with continuous 1st derivative (velocity)
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FMath::EaseStep(T Min, T Max, T Value, T EaseIn, T EaseOut)
{
	/*
		f(x) = A + Bx + Cx^2
		f'(x) = B + 2Cx

	Ease in:
		f(0) = 0 => A = 0
		f'(0) = 0 => B = 0
		f'(s) = k => B + 2Cs = k => C = (k - B) / 2s => k / 2s

	Ease out:
		f(0) = 0 => A = 0
		f'(0) = k => B = k
		f'(t) = 0 => B + 2Ct = 0 => C = -k / 2t

	Linear:
		w = 1 - s - t
		h = 1 - k*s/2 - k*t/2
		k = h/w

		k = (1 - k*s/2 - k*t/2) / (1 - s - t)
		k * (1 - s - t) = 1 - k*s/2 - k*t/2
		k - k*s - k*t = 1 - k*s/2 - k*t/2
		k = 1 + k*s/2 + k*t/2
		1 = k - k*s/2 + k*t/2
		1 = k * (1 - s/2 - t/2)
		k = 1 / (1 - s/2 - t/2)
		k = 2 / (2 - s - t)

	Evaldraw script:
		easeStep(x,s,t)
		{
			k = 2 / (2 - s - t);

			if (s > 0 && x < s)
				return k * x^2 / (2 * s);
			else if (t > 0 && x > 1 - t)
				return k * (x - s / 2 - (t + x - 1)^2 / (2 * t));
			else
				return k * (x - s / 2);
		}
	*/

	F_ASSERT(EaseIn >= 0 && EaseOut >= 0 && EaseIn + EaseOut <= Max - Min);

	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T DurationRcp = 1 / (Max - Min);
	const T s = EaseIn * DurationRcp; // Normalized ease-in
	const T t = EaseOut * DurationRcp; // Normalized ease-out
	const T x = (Value - Min) * DurationRcp; // Normalized time
	const T k = 2 / (2 - s - t); // Linear slope

	if (s > 0 && x < s)
		return k * x * x / (2 * s); // Ease-in polynomial
	else if (t > 0 && x > 1 - t)
		return k * (x - T(0.5) * s - (t + x - 1) * (t + x - 1) / (2 * t)); // Ease-out polynomial
	else
		return k * (x - T(0.5) * s); // Linear
}

// ----------------------------------------------------------------
// Function:	EaserStep
// Description:	3rd degree function with continuous 2nd derivative (acceleration)
// ----------------------------------------------------------------
template <typename T>
F_INLINE constexpr T FMath::EaserStep(T Min, T Max, T Value, T EaseIn, T EaseOut)
{
	/*
	Evaldraw script:
		easerStep(x,s,t)
		{
			k = 3 / (3 - s - t);

			if (s > 0 && x < s)
				return k * x^2 * (3 * s - x) / (3 * s^2);
			else if (t > 0 && x > 1 - t)
				return k * (x - s / 3 - (t + x - 1)^3 / (3 * t^2));
			else
				return k * (x - s / 3);
		}
	*/

	F_ASSERT(EaseIn >= 0 && EaseOut >= 0 && EaseIn + EaseOut <= Max - Min);

	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T DurationRcp = 1 / (Max - Min);
	const T s = EaseIn * DurationRcp; // Normalized ease-in
	const T t = EaseOut * DurationRcp; // Normalized ease-out
	const T x = (Value - Min) * DurationRcp; // Normalized time
	const T k = 3 / (3 - s - t); // Linear slope

	if (s > 0 && x < s)
		return k * x * x * (3 * s - x) / (3 * s * s); // Ease-in polynomial
	else if (t > 0 && x > 1 - t)
		return k * (x - s / 3 - (t + x - 1) * (t + x - 1) * (t + x - 1) / (3 * t * t)); // Ease-out polynomial
	else
		return k * (x - s / 3); // Linear
}
