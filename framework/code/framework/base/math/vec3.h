// ----------------------------------------------------------------
// File: vec3.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "math.h"

// ----------------------------------------------------------------
// Class:		FVector3
// Description:	3-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class FVector3
{
public:
	// Construct a zero vector
	F_INLINE constexpr FVector3() : x(0), y(0), z(0) { }
	// Construct from three scalars representing x, y, z
	F_INLINE constexpr FVector3(T a, T b, T c) : x(a), y(b), z(c) { }
	// Construct a copy of another vector
	constexpr FVector3(const FVector3<T>&) = default;
	// Construct from a scalar representing all components
	F_INLINE explicit constexpr FVector3(T a) : x(a), y(a), z(a) { }
	// Construct from a pointer to three scalars
	F_INLINE explicit constexpr FVector3(T* p) { x = p[0]; y = p[1]; z = p[2]; }
	// Typecast from another vector type
	template <typename T2, typename = std::enable_if_t<!std::is_same_v<T, T2>>>
	F_INLINE explicit constexpr FVector3(const FVector3<T2>& a) : x(T(a.x)), y(T(a.y)), z(T(a.z)) { }

	// Negate vector
	F_INLINE FVector3<T> operator - () const { return FVector3(-x, -y, -z); }
	// Add vectors
	F_INLINE FVector3<T> operator + (const FVector3<T>& a) const { return FVector3(x + a.x, y + a.y, z + a.z); }
	// Subtract vectors
	F_INLINE FVector3<T> operator - (const FVector3<T>& a) const { return FVector3(x - a.x, y - a.y, z - a.z); }
	// Multiply vectors component-wise
	F_INLINE FVector3<T> operator * (const FVector3<T>& a) const { return FVector3(x * a.x, y * a.y, z * a.z); }
	// Divide vectors component-wise
	F_INLINE FVector3<T> operator / (const FVector3<T>& a) const { return FVector3(x / a.x, y / a.y, z / a.z); }
	// Multiply vector by scalar
	F_INLINE friend FVector3<T> operator * (const FVector3<T>& a, const T& b) { return FVector3(a.x * b, a.y * b, a.z * b); }
	// Multiply scalar by vector
	F_INLINE friend FVector3<T> operator * (const T& b, const FVector3<T>& a) { return FVector3(a.x * b, a.y * b, a.z * b); }
	// Divide vector by scalar
	F_INLINE friend FVector3<T> operator / (const FVector3<T>& a, const T& b) { return FVector3(a.x / b, a.y / b, a.z / b); }
	// Add and assign
	F_INLINE void operator += (const FVector3<T>& a) { x += a.x; y += a.y; z += a.z; }
	// Subtract and assign
	F_INLINE void operator -= (const FVector3<T>& a) { x -= a.x; y -= a.y; z -= a.z; }
	// Multiply and assign component-wise
	F_INLINE void operator *= (const FVector3<T>& a) { x *= a.x; y *= a.y; z *= a.z; }
	// Multiply and assign by scalar
	F_INLINE void operator *= (T a) { x *= a; y *= a; z *= a; }
	// Divide and assign by scalar
	F_INLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; }
	// Compare equality
	F_INLINE bool operator == (const FVector3<T>& a) const { return (x == a.x && y == a.y && z == a.z); }
	// Compare inequality
	F_INLINE bool operator != (const FVector3<T>& a) const { return (x != a.x || y != a.y || z != a.z); }
	// Assign vector
	constexpr FVector3<T>& operator = (const FVector3<T>&) = default;
	// Access component by index
	F_INLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 3); return *(&x + i); }
	// Access component by index (const)
	F_INLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 3); return *(&x + i); }

	// Returns the dot product of two vectors
	static T Dot(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the length/magnitude of the vector
	static T Length(const FVector3<T>& v);
	// Returns the squared length/magnitude of the vector
	static T LengthSqr(const FVector3<T>& v);
	// Returns the distance between two points
	static T Distance(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the squared distance between two points
	static T DistanceSqr(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the cross product of two vectors
	static FVector3<T> Cross(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the normalized vector
	static FVector3<T> Normalize(const FVector3<T>& v);
	// Returns the normalized vector and outputs the original length
	static FVector3<T> Normalize(const FVector3<T>& v, T& rOutLength);
	// Returns the normalized vector (safe for zero-length)
	static FVector3<T> NormalizeSafe(const FVector3<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns the normalized vector orthogonal to reference
	static FVector3<T> OrthoNormalize(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the reflected vector around the given normal
	static FVector3<T> Reflect(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the projection of a vector onto another
	static FVector3<T> Project(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the reciprocal of all components
	static FVector3<T> Rcp(const FVector3<T>& v);
	// Returns the component-wise minimum of two vectors
	static FVector3<T> Min(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the component-wise maximum of two vectors
	static FVector3<T> Max(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the component-wise clamped vector
	static FVector3<T> Clamp(const FVector3<T>& Value, const FVector3<T>& Min, const FVector3<T>& Max);
	// Returns true if all components are almost equal
	static bool IsAlmostEqual(const FVector3<T>& a, const FVector3<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if all components are zero
	static bool IsZero(const FVector3<T>& v);
	// Returns true if the vector is normalized
	static bool IsNormalized(const FVector3<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if two vectors are orthogonal
	static bool IsOrthogonal(const FVector3<T>& a, const FVector3<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());

public:
	T x,y,z;
};

// ----------------------------------------------------------------
// Function:	Dot
// Description:	Computes the dot product of two vectors
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector3<T>::Dot(const FVector3<T>& a, const FVector3<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Length
// Description:	Returns the length/magnitude of the vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector3<T>::Length(const FVector3<T>& v)
{
	return FMath::Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

// ----------------------------------------------------------------
// Function:	LengthSqr
// Description:	Returns the squared length/magnitude of the vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector3<T>::LengthSqr(const FVector3<T>& v)
{
	return v.x * v.x + v.y * v.y + v.z * v.z;
}

// ----------------------------------------------------------------
// Function:	Distance
// Description:	Returns the distance between two points
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector3<T>::Distance(const FVector3<T>& a, const FVector3<T>& b)
{
	return Length(a - b);
}

// ----------------------------------------------------------------
// Function:	DistanceSqr
// Description:	Returns the squared distance between two points
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector3<T>::DistanceSqr(const FVector3<T>& a, const FVector3<T>& b)
{
	return LengthSqr(a - b);
}

// ----------------------------------------------------------------
// Function:	Cross
// Description:	Computes the cross product of two vectors
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Cross(const FVector3<T>& a, const FVector3<T>& b)
{
	return FVector3<T>(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description:	Returns normalized vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Normalize(const FVector3<T>& v)
{
	const T LengthSqr = v.x * v.x + v.y * v.y + v.z * v.z;
	F_ASSERT(LengthSqr > 0);

	const T LengthRcp = FMath::SqrtRcp(LengthSqr);
	return FVector3<T>(
		v.x * LengthRcp,
		v.y * LengthRcp,
		v.z * LengthRcp
	);
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description:	Returns normalized vector and outputs original length
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Normalize(const FVector3<T>& v, T& rOutLength)
{
	rOutLength = FMath::Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	F_ASSERT(rOutLength > 0);

	const T LengthRcp = FMath::Rcp(rOutLength);
	return FVector3<T>(
		v.x * LengthRcp,
		v.y * LengthRcp,
		v.z * LengthRcp
	);
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description:	Returns normalized vector with zero-length check
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::NormalizeSafe(const FVector3<T>& v, T Epsilon)
{
	const T LengthSqr = v.x * v.x + v.y * v.y + v.z * v.z;
	if (LengthSqr > Epsilon)
	{
		const T LengthRcp = FMath::SqrtRcp(LengthSqr);
		return FVector3<T>(
			v.x * LengthRcp,
			v.y * LengthRcp,
			v.z * LengthRcp
		);
	}

	return v;
}

// ----------------------------------------------------------------
// Function:	OrthoNormalize
// Description:	Returns orthonormalized vector using Gram-Schmidt
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::OrthoNormalize(const FVector3<T>& a, const FVector3<T>& b)
{
	return NormalizeSafe(a - b * Dot(a, b));
}

// ----------------------------------------------------------------
// Function:	Reflect
// Description:	Reflects vector around normal
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Reflect(const FVector3<T>& a, const FVector3<T>& b)
{
	F_ASSERT_MSG(IsNormalized(b), "Not normalized");
	return a - T(2) * Dot(a, b) * b;
}

// ----------------------------------------------------------------
// Function:	Project
// Description:	Projects vector onto another vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Project(const FVector3<T>& a, const FVector3<T>& b)
{
	F_ASSERT_MSG(IsNormalized(b), "Not normalized");
	return b * Dot(a, b);
}

// ----------------------------------------------------------------
// Function:	Rcp
// Description:	Returns the reciprocal of all components
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Rcp(const FVector3<T>& v)
{
	return FVector3(FMath::Rcp(v.x), FMath::Rcp(v.y), FMath::Rcp(v.z));
}

// ----------------------------------------------------------------
// Function:	Min
// Description:	Returns component-wise minimum
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Min(const FVector3<T>& a, const FVector3<T>& b)
{
	return FVector3<T>(FMin(a.x, b.x), FMin(a.y, b.y), FMin(a.z, b.z));
}

// ----------------------------------------------------------------
// Function:	Max
// Description:	Returns component-wise maximum
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Max(const FVector3<T>& a, const FVector3<T>& b)
{
	return FVector3<T>(FMax(a.x, b.x), FMax(a.y, b.y), FMax(a.z, b.z));
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description:	Clamps vector components to specified range
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector3<T>::Clamp(const FVector3<T>& Value, const FVector3<T>& Min, const FVector3<T>& Max)
{
	return FVector3<T>(FClamp(Value.x, Min.x, Max.x), FClamp(Value.y, Min.y, Max.y), FClamp(Value.z, Min.z, Max.z));
}

// ----------------------------------------------------------------
// Function:	IsAlmostEqual
// Description:	Returns true if all components are almost equal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector3<T>::IsAlmostEqual(const FVector3<T>& a, const FVector3<T>& b, T Epsilon)
{
	return FMath::IsAlmostEqual(a.x, b.x, Epsilon) && FMath::IsAlmostEqual(a.y, b.y, Epsilon) && FMath::IsAlmostEqual(a.z, b.z, Epsilon);
}

// ----------------------------------------------------------------
// Function:	IsZero
// Description:	Returns true if all components are zero
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector3<T>::IsZero(const FVector3<T>& v)
{
	return v.x == T(0) && v.y == T(0) && v.z == T(0);
}

// ----------------------------------------------------------------
// Function:	IsNormalized
// Description:	Returns true if the vector is normalized
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector3<T>::IsNormalized(const FVector3<T>& v, T Epsilon)
{
	return FMath::Abs(LengthSqr(v) - T(1)) < Epsilon;
}

// ----------------------------------------------------------------
// Function:	IsOrthogonal
// Description:	Returns true if two vectors are orthogonal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector3<T>::IsOrthogonal(const FVector3<T>& a, const FVector3<T>& b, T Epsilon)
{
	return FMath::Abs(Dot(a, b)) < Epsilon;
}

// Type definitions for common vector types using GLSL style names
using vec3 = FVector3<float32>;
using ivec3 = FVector3<int32>;

// Keep vectors trivially copyable so they work with std::atomic and memcpy
F_ASSERT_STATIC(std::is_trivially_copyable_v<vec3>);
F_ASSERT_STATIC(std::is_trivially_copyable_v<ivec3>);
