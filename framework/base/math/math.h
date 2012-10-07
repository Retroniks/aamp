// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: math.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/libc.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMath
{
public:
	// Degrees to radians
	static F_FORCEINLINE fp32 DegToRad(fp32 Deg) { return Deg * 0.01745329251f; }
	// Radians to degrees
	static F_FORCEINLINE fp32 RadToDeg(fp32 Rad) { return Rad * 57.29577951f; }

	// Linear interpolation
	template <typename T1, typename T2> static F_FORCEINLINE T1 Lerp(const T1& a, const T1& b, T2 t);

	// Returns 1 if the Value parameter is greater than or equal to the Edge parameter, otherwise 0
	template <typename T> static T Step(T Edge, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a Sin curve between 0 and 1 is used
	template <typename T> static T SinStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a boing-like curve is used. This curve goes beyond 1
	template <typename T> static T BoingStep(T Min, T Max, T Value);
	// Returns 0 for values less than Min and 1 for values greater than Max. For other values a smooth Hermite curve between 0 and 1 is used
	template <typename T> static T SmoothStep(T Min, T Max, T Value);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Lerp
// Description: Linear interpolation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T1, typename T2>
T1 FMath::Lerp(const T1& a, const T1& b, T2 t)
{
	return T1(a + t * (b - a));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Step
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
static T FMath::Step(T Edge, T Value)
{
	return Value >= Edge ? T(1) : T(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SinStep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
static T FMath::SinStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	T t = (Value - Min) / (Max - Min);
	return FSin(T(F_FP64_PIHALF) * t);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BoingStep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
T FMath::BoingStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	T t = (Value - Min) / (Max - Min);
	return (FSin(t * (T)F_FP64_PI * ((T)0.2 + (T)2.5 * t * t * t)) * FPow((T)1 - t, (T)2.2) + t) * ((T)1 + ((T)1.2 * ((T)1 - t)));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SmoothStep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
T FMath::SmoothStep(T Min, T Max, T Value)
{
	if (Value <= Min)
		return T(0);
	if (Value >= Max)
		return T(1);

	T t = (Value - Min) / (Max - Min);
	return t * t * (T(3) - t - t);
}
