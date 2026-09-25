// ----------------------------------------------------------------
// File: vec2.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "math.h"

// ----------------------------------------------------------------
// Class:		FVector2
// Description:	2-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class FVector2
{
public:
	// Construct a zero vector
	F_INLINE constexpr FVector2() : x(0), y(0) { }
	// Construct from two scalars representing x, y
	F_INLINE constexpr FVector2(T a, T b) : x(a), y(b) { }
	// Construct a copy of another vector
	constexpr FVector2(const FVector2<T>&) = default;
	// Construct from a scalar representing all components
	F_INLINE explicit constexpr FVector2(T a) : x(a), y(a) { }
	// Construct from a pointer to two scalars
	F_INLINE explicit constexpr FVector2(T* p) { x = p[0]; y = p[1]; }
	// Typecast from another vector type
	template <typename T2, typename = std::enable_if_t<!std::is_same_v<T, T2>>>
	F_INLINE explicit constexpr FVector2(const FVector2<T2>& a) : x(T(a.x)), y(T(a.y)) { }

	// Negate vector
	F_INLINE FVector2<T> operator - () const { return FVector2(-x, -y); }
	// Add vectors
	F_INLINE FVector2<T> operator + (const FVector2<T>& a) const { return FVector2(x + a.x, y + a.y); }
	// Subtract vectors
	F_INLINE FVector2<T> operator - (const FVector2<T>& a) const { return FVector2(x - a.x, y - a.y); }
	// Multiply vectors component-wise
	F_INLINE FVector2<T> operator * (const FVector2<T>& a) const { return FVector2(x * a.x, y * a.y); }
	// Divide vectors component-wise
	F_INLINE FVector2<T> operator / (const FVector2<T>& a) const { return FVector2(x / a.x, y / a.y); }
	// Multiply vector by scalar
	F_INLINE friend FVector2<T> operator * (const FVector2<T>& a, const T& b) { return FVector2(a.x * b, a.y * b); }
	// Multiply scalar by vector
	F_INLINE friend FVector2<T> operator * (const T& b, const FVector2<T>& a) { return FVector2(a.x * b, a.y * b); }
	// Divide vector by scalar
	F_INLINE friend FVector2<T> operator / (const FVector2<T>& a, const T& b) { return FVector2(a.x / b, a.y / b); }
	// Add and assign
	F_INLINE void operator += (const FVector2<T>& a) { x += a.x; y += a.y; }
	// Subtract and assign
	F_INLINE void operator -= (const FVector2<T>& a) { x -= a.x; y -= a.y; }
	// Multiply and assign component-wise
	F_INLINE void operator *= (const FVector2<T>& a) { x *= a.x; y *= a.y; }
	// Multiply and assign by scalar
	F_INLINE void operator *= (T a) { x *= a; y *= a; }
	// Divide and assign by scalar
	F_INLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; }
	// Compare equality
	F_INLINE bool operator == (const FVector2<T>& a) const { return (x == a.x && y == a.y); }
	// Compare inequality
	F_INLINE bool operator != (const FVector2<T>& a) const { return (x != a.x || y != a.y); }
	// Assign vector
	constexpr FVector2<T>& operator = (const FVector2<T>&) = default;
	// Access component by index
	F_INLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 2); return *(&x + i); }
	// Access component by index (const)
	F_INLINE  const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 2); return *(&x + i); }

	// Returns the dot product of two vectors
	static T Dot(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the length/magnitude of the vector
	static T Length(const FVector2<T>& v);
	// Returns the squared length/magnitude of the vector
	static T LengthSqr(const FVector2<T>& v);
	// Returns the distance between two points
	static T Distance(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the squared distance between two points
	static T DistanceSqr(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the normalized vector
	static FVector2<T> Normalize(const FVector2<T>& v);
	// Returns the normalized vector (safe for zero-length)
	static FVector2<T> NormalizeSafe(const FVector2<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns the reflected vector around the given normal
	static FVector2<T> Reflect(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the projection of a vector onto another
	static FVector2<T> Project(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the reciprocal of all components
	static FVector2<T> Rcp(const FVector2<T>& v);
	// Returns the component-wise minimum of two vectors
	static FVector2<T> Min(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the component-wise maximum of two vectors
	static FVector2<T> Max(const FVector2<T>& a, const FVector2<T>& b);
	// Returns the component-wise clamped vector
	static FVector2<T> Clamp(const FVector2<T>& Value, const FVector2<T>& Min, const FVector2<T>& Max);
	// Returns true if all components are almost equal
	static bool IsAlmostEqual(const FVector2<T>& a, const FVector2<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if all components are zero
	static bool IsZero(const FVector2<T>& v);
	// Returns true if the vector is normalized
	static bool IsNormalized(const FVector2<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if two vectors are orthogonal
	static bool IsOrthogonal(const FVector2<T>& a, const FVector2<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());

public:
	T x,y;
};

// ----------------------------------------------------------------
// Function:	Dot
// Description:	Computes the dot product of two vectors
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::Dot(const FVector2<T>& a, const FVector2<T>& b)
{
	return a.x*b.x + a.y*b.y;
}

// ----------------------------------------------------------------
// Function:	Length
// Description:	Returns the length/magnitude of the vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::Length(const FVector2<T>& v)
{
	return FMath::Sqrt(v.x * v.x + v.y * v.y);
}

// ----------------------------------------------------------------
// Function:	LengthSqr
// Description:	Returns the squared length/magnitude of the vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::LengthSqr(const FVector2<T>& v)
{
	return v.x * v.x + v.y * v.y;
}

// ----------------------------------------------------------------
// Function:	Distance
// Description:	Returns the distance between two points
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::Distance(const FVector2<T>& a, const FVector2<T>& b)
{
	return Length(a - b);
}

// ----------------------------------------------------------------
// Function:	DistanceSqr
// Description:	Returns the squared distance between two points
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::DistanceSqr(const FVector2<T>& a, const FVector2<T>& b)
{
	return LengthSqr(a - b);
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description:	Returns normalized vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Normalize(const FVector2<T>& v)
{
	const T LengthSqr = v.x * v.x + v.y * v.y;
	F_ASSERT(LengthSqr > 0);

	const T LengthRcp = FMath::SqrtRcp(LengthSqr);
	return FVector2<T>(
		v.x * LengthRcp,
		v.y * LengthRcp
	);
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description:	Returns normalized vector with zero-length check
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::NormalizeSafe(const FVector2<T>& v, T Epsilon)
{
	const T LengthSqr = v.x * v.x + v.y * v.y;
	if (LengthSqr > Epsilon)
	{
		const T LengthRcp = FMath::SqrtRcp(LengthSqr);
		return FVector2<T>(
			v.x * LengthRcp,
			v.y * LengthRcp
		);
	}

	return v;
}

// ----------------------------------------------------------------
// Function:	Reflect
// Description:	Reflects vector around normal
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Reflect(const FVector2<T>& a, const FVector2<T>& b)
{
	F_ASSERT_MSG(IsNormalized(b), "Not normalized");
	return a - T(2) * Dot(a, b) * b;
}

// ----------------------------------------------------------------
// Function:	Project
// Description:	Projects vector onto another vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Project(const FVector2<T>& a, const FVector2<T>& b)
{
	F_ASSERT_MSG(IsNormalized(b), "Not normalized");
	return b * Dot(a, b);
}

// ----------------------------------------------------------------
// Function:	Rcp
// Description:	Returns the reciprocal of all components
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Rcp(const FVector2<T>& v)
{
	return FVector2(FMath::Rcp(v.x), FMath::Rcp(v.y));
}

// ----------------------------------------------------------------
// Function:	Min
// Description:	Returns component-wise minimum
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Min(const FVector2<T>& a, const FVector2<T>& b)
{
	return FVector2<T>(FMin(a.x, b.x), FMin(a.y, b.y));
}

// ----------------------------------------------------------------
// Function:	Max
// Description:	Returns component-wise maximum
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Max(const FVector2<T>& a, const FVector2<T>& b)
{
	return FVector2<T>(FMax(a.x, b.x), FMax(a.y, b.y));
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description:	Clamps vector components to specified range
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Clamp(const FVector2<T>& Value, const FVector2<T>& Min, const FVector2<T>& Max)
{
	return FVector2<T>(FClamp(Value.x, Min.x, Max.x), FClamp(Value.y, Min.y, Max.y));
}

// ----------------------------------------------------------------
// Function:	IsAlmostEqual
// Description:	Returns true if all components are almost equal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector2<T>::IsAlmostEqual(const FVector2<T>& a, const FVector2<T>& b, T Epsilon)
{
	return FMath::IsAlmostEqual(a.x, b.x, Epsilon) && FMath::IsAlmostEqual(a.y, b.y, Epsilon);
}

// ----------------------------------------------------------------
// Function:	IsZero
// Description:	Returns true if all components are zero
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector2<T>::IsZero(const FVector2<T>& v)
{
	return v.x == T(0) && v.y == T(0);
}

// ----------------------------------------------------------------
// Function:	IsNormalized
// Description:	Returns true if the vector is normalized
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector2<T>::IsNormalized(const FVector2<T>& v, T Epsilon)
{
	return FMath::Abs(LengthSqr(v) - T(1)) < Epsilon;
}

// ----------------------------------------------------------------
// Function:	IsOrthogonal
// Description:	Returns true if two vectors are orthogonal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector2<T>::IsOrthogonal(const FVector2<T>& a, const FVector2<T>& b, T Epsilon)
{
	return FMath::Abs(Dot(a, b)) < Epsilon;
}

// Type definitions for common vector types using GLSL style names
using vec2 = FVector2<float32>;
using ivec2 = FVector2<int32>;

// Keep vectors trivially copyable so they work with std::atomic and memcpy
F_ASSERT_STATIC(std::is_trivially_copyable_v<vec2>);
F_ASSERT_STATIC(std::is_trivially_copyable_v<ivec2>);
