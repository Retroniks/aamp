// ----------------------------------------------------------------
// File: math.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Function:	FMath
// Description: N/A
// ----------------------------------------------------------------
class FMath
{
public:
	// TODO: Replace with static constexp when supported
	static const fp32 PI;
	static const fp64 PI_FP64;
	static const fp32 PI_TWO;
	static const fp64 PI_TWO_FP64;
	static const fp32 PI_HALF;
	static const fp64 PI_HALF_FP64;

	// Absolute value
	static int Abs(int);
	// Absolute value
	static fp32 Abs(fp32);
	// Absolute value
	static fp64 Abs(fp64);
	// Returns the sign
	static F_INLINE int Sign(int x) { return x >= 0 ? 1 : -1; }
	// Returns the sign
	static fp32 Sign(fp32);
	// Returns the sign
	static fp64 Sign(fp64);
	// Fraction
	static fp32 Frac(fp32, fp32* pIntegerPart = nullptr);
	// Fraction
	static fp64 Frac(fp64, fp64* pIntegerPart = nullptr);
	// Ceil of a float value
	static fp32 Ceil(fp32);
	// Ceil
	static fp64 Ceil(fp64);
	// Floor
	static fp32 Floor(fp32);
	// Floor
	static fp64 Floor(fp64);
	// Round to nearest integral value
	static fp32 Round(fp32);
	// Round to nearest integral value
	static fp64 Round(fp64);
	// Round to nearest integer
	static int RoundInt(fp32);
	// Round to nearest integer
	static int RoundInt(fp64);
	// Round to the smallest power-of-two that is greater than the specified value
	static uint32 RoundNextPow2(uint32);

	// ----------------------------------------------------------------
	// Comparison

	// Returns true the specified values are almost equal
	static bool AlmostEqual(fp32 a, fp32 b, fp32 Epsilon = F_FP32_SMALL_NUMBER);
	// Returns true the specified values are almost equal
	static bool AlmostEqual(fp64 a, fp64 b, fp64 Epsilon = F_FP32_SMALL_NUMBER);

	// Returns true if the specific value is almost zero
	static bool AlmostZero(fp32 a, fp32 Epsilon = F_FP32_SMALL_NUMBER);
	// Returns true if the specifiis almost zero
	static bool AlmostZero(fp64 a, fp64 Epsilon = F_FP32_SMALL_NUMBER);

	// ----------------------------------------------------------------
	// Arithmetic

	// e^x
	static fp32 Exp(fp32);
	// e^x
	static fp64 Exp(fp64);
	// 2^x
	static fp32 Exp2(fp32);
	// 2^x
	static fp64 Exp2(fp64);
	// x^y
	static fp32 Pow(fp32, fp32);
	// x^y
	static fp64 Pow(fp64, fp64);
	// 1/x
	template <typename T> static F_INLINE T Rcp(T v) { return T(1) / v; }
	// Square
	template <typename T> static F_INLINE T Square(T v) { return v * v; }
	// Square root
	static fp32 Sqrt(fp32);
	// Square root
	static fp64 Sqrt(fp64);
	// 1 / square root
	static fp32 SqrtRcp(fp32);
	// 1 / square root
	static fp64 SqrtRcp(fp64);
	// Natural logarithm
	static fp32 Log(fp32);
	// Natural logarithm
	static fp64 Log(fp64);
	// Base 2 logarithm
	static fp32 Log2(fp32);
	// Base 2 logarithm
	static fp64 Log2(fp64);
	// Base 2 logarithm
	static uint32 Log2(uint32);
	// Base 10 logarithm
	static int Log10(int);
	// Base 10 logarithm
	static fp32 Log10(fp32);
	// Base 10 logarithm
	static fp64 Log10(fp64);
	// Returns true if the specified integer is a power of two
	static bool IsPow2(int);
	// Floating-point modulo
	static fp32 Modulo(fp32 x, fp32 y);
	// Floating-point modulo
	static fp64 Modulo(fp64 x, fp64 y);

	// ----------------------------------------------------------------
	// Trigonometry

	// Returns both sine and cosine of x, expressed in radians
	static void SinCos(fp32, fp32& rSin, fp32& rCos);
	// Returns both sine and cosine of x, expressed in radians
	static void SinCos(fp64, fp64& rSin, fp64& rCos);

	// Returns the sine of x, expressed in radians
	static fp32 Sin(fp32);
	// Returns the sine of x, expressed in radians
	static fp64 Sin(fp64);

	// Returns the cosine of x, expressed in radians
	static fp32 Cos(fp32);
	// Returns the cosine of x, expressed in radians
	static fp64 Cos(fp64);

	// Returns the tangent of x, expressed in radians
	static fp32 Tan(fp32);
	// Returns the tangent of x, expressed in radians
	static fp64 Tan(fp64);

	// Returns the cotangent of x, expressed in radians
	static fp32 Cot(fp32);
	// Returns the cotangent of x, expressed in radians
	static fp64 Cot(fp64);

	// Returns the principal value of the arc sine of x, expressed in radians
	static fp32 ArcSin(fp32);
	// Returns the principal value of the arc sine of x, expressed in radians
	static fp64 ArcSin(fp64);

	// Returns the principal value of the arc cosine of x, expressed in radians
	static fp32 ArcCos(fp32);
	// Returns the principal value of the arc cosine of x, expressed in radians
	static fp64 ArcCos(fp64);

	// Returns the principal value of the arc tangent of x, expressed in radians
	static fp32 ArcTan(fp32);
	// Returns the principal value of the arc tangent of x, expressed in radians
	static fp64 ArcTan(fp64);

	// Returns the principal value of the arc tangent of y/x, expressed in radians
	static fp32 ArcTan2(fp32, fp32);
	// Returns the principal value of the arc tangent of y/x, expressed in radians
	static fp64 ArcTan2(fp64, fp64);

	// Degrees to radians
	template <typename T> static T DegToRad(T Deg) { return Deg * (T)0.01745329251; }
	// Radians to degrees
	template <typename T> static T RadToDeg(T Rad) { return Rad * (T)57.29577951; }

	// ----------------------------------------------------------------
	// Interpolation

	// Linear interpolation
	template <typename T1, typename T2> static F_INLINE T1 Lerp(const T1& a, const T1& b, T2 t);

	// Returns 1 if the Value parameter is greater than or equal to the Edge parameter, otherwise 0
	template <typename T> static F_INLINE T Step(T Edge, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a Sin curve between 0 and 1 is used
	template <typename T> static F_INLINE T SinStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a boing-like curve is used. This curve goes beyond 1
	template <typename T> static F_INLINE T BoingStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a smooth Hermite curve between 0 and 1 is used
	template <typename T> static F_INLINE T SmoothStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values Ken Perlins improved smooth step function is used which has zero 1st and 2nd order derivatives at x=0 and x=1
	template <typename T> static F_INLINE T SmootherStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. TBA
	template <typename T> static F_INLINE T EaseStep(T Min, T Max, T Value, T EaseIn, T EaseOut);
	// Returns 0 for values less than Min and 1 for values greater than Max. TBA
	template <typename T> static F_INLINE T EaserStep(T Min, T Max, T Value, T EaseIn, T EaseOut);
};

// ----------------------------------------------------------------
// Function:	Lerp
// Description: Linear interpolation
// ----------------------------------------------------------------
template <typename T1, typename T2>
T1 FMath::Lerp(const T1& a, const T1& b, T2 t)
{
	return T1(a + t * (b - a));
}

// ----------------------------------------------------------------
// Function:	Step
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FMath::Step(T Edge, T Value)
{
	return Value >= Edge ? T(1) : T(0);
}

// ----------------------------------------------------------------
// Function:	SinStep
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FMath::SinStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T x = (Value - Min) / (Max - Min);
	return Sin(T(FMath::PI_HALF_FP64) * x);
}

// ----------------------------------------------------------------
// Function:	BoingStep
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FMath::BoingStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	const T x = (Value - Min) / (Max - Min);
	return (Sin(x * (T)FMath::PI_FP64 * ((T)0.2 + (T)2.5 * x * x * x)) * Pow((T)1 - x, (T)2.2) + x) * ((T)1 + ((T)1.2 * ((T)1 - x)));
}

// ----------------------------------------------------------------
// Function:	SmoothStep
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FMath::SmoothStep(T Min, T Max, T Value)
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
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FMath::SmootherStep(T Min, T Max, T Value)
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
// Description: 2nd degree function with continuous 1st derivative (velocity)
// ----------------------------------------------------------------
template <typename T>
T FMath::EaseStep(T Min, T Max, T Value, T EaseIn, T EaseOut)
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
// Description: 3rd degree function with continuous 2nd derivative (acceleration)
// ----------------------------------------------------------------
template <typename T>
T FMath::EaserStep(T Min, T Max, T Value, T EaseIn, T EaseOut)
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
