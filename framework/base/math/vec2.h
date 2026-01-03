// ----------------------------------------------------------------
// File: vec2.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "math.h"
#include "numericlimits.h"

// ----------------------------------------------------------------
// Class:		FVector2
// Description: 2-dimensional cartesian vector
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
	F_INLINE constexpr FVector2(const FVector2<T>& a) : x(a.x), y(a.y) { }
	// Construct from a scalar representing all componenets
	F_INLINE explicit constexpr FVector2(T a) : x(a), y(a) { }
	// Construct from a pointer to two scalars
	F_INLINE explicit constexpr FVector2(T* p) { x = p[0]; y = p[1]; }
	// Typecast a vector of another type
	template <typename T2> F_INLINE explicit constexpr FVector2(const FVector2<T2>& a) : x((T)a.x), y((T)a.y) { }

	// operator -
	F_INLINE FVector2<T> operator - () const { return FVector2(-x, -y); }
	// operator +
	F_INLINE FVector2<T> operator + (const FVector2<T>& a) const { return FVector2(x + a.x, y + a.y); }
	// operator -
	F_INLINE FVector2<T> operator - (const FVector2<T>& a) const { return FVector2(x - a.x, y - a.y); }
	// operator *
	F_INLINE FVector2<T> operator * (const FVector2<T>& a) const { return FVector2(x * a.x, y * a.y); }
	// operator /
	F_INLINE FVector2<T> operator / (const FVector2<T>& a) const { return FVector2(x / a.x, y / a.y); }
	// operator +=
	F_INLINE void operator += (const FVector2<T>& a) { x += a.x; y += a.y; }
	// operator -=
	F_INLINE void operator -= (const FVector2<T>& a) { x -= a.x; y -= a.y; }
	// operator *=
	F_INLINE void operator *= (const FVector2<T>& a) { x *= a.x; y *= a.y; }
	// operator *=
	F_INLINE void operator *= (T a) { x *= a; y *= a; }
	// operator /=
	F_INLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; }
	// operator ==
	F_INLINE bool operator == (const FVector2<T>& a) const { return (x == a.x && y == a.y); }
	// operator !=
	F_INLINE bool operator != (const FVector2<T>& a) const { return (x != a.x || y != a.y); }
	// operator =
	F_INLINE const FVector2<T>& operator = (const FVector2<T>& a) { x = a.x; y = a.y; return *this; }
	// operator []
	F_INLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
	// operator []
	F_INLINE  const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
	// operator *
	F_INLINE friend FVector2<T> operator * (const FVector2<T>& a, const T& b) { return FVector2(a.x * b, a.y * b); }
	// operator *
	F_INLINE friend FVector2<T> operator * (const T& b, const FVector2<T>& a) { return FVector2(a.x * b, a.y * b); }
	// operator /
	F_INLINE friend FVector2<T> operator / (const FVector2<T>& a, const T& b) { return FVector2(a.x / b, a.y / b); }

	// Returns the length/magnitude of this vector
	F_INLINE T GetLength() const { return (T)FMath::Sqrt(x * x + y * y); }
	// Returns the squared length/magnitude of this vector
	F_INLINE T GetLengthSqr() const { return x * x + y * y; }
	// Returns the distance from this point to another point
	F_INLINE T GetDistance(const FVector2<T>& Other) const { return (*this - Other).GetLength(); }
	// Returns the squared distance from this point to another point
	F_INLINE T GetDistanceSqr(const FVector2<T>& Other) const { return (*this - Other).GetLengthSqr(); }
	// Returns the reciprocal of all components
	F_INLINE FVector2<T> GetReciprocal() const { return FVector2(FMath::Rcp(x), FMath::Rcp(y)); }
	// Returns true if all components are zero
	F_INLINE bool IsZero() const { return x == T(0) && y == T(0); }
	// Returns true if this vector is considered normalized
	F_INLINE bool IsNormalized(T Epsilon = FNumericLimits<T>::GetEpsilonNormal()) const { return FMath::Abs(GetLengthSqr() - T(1)) < Epsilon; }
	// Returns true if this vector is considered orthagonal to the other given vector
	F_INLINE bool IsOrthogonal(const FVector2<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal()) const { return FMath::Abs(Dot(*this, v)) < Epsilon; }

	// Component-wise multiplication
	void ComponentMultiply(const FVector2<T>& a) { x *= a.x; y *= a.y; }
	// Normalize and return the previous length
	T Normalize();
	// Normalize with zero-length safe check and return the previous length
	T NormalizeSafe(T Epsilon = FNumericLimits<T>::GetEpsilonNormal());

	// Returns the dot product
	static T Dot(const FVector2<T>& a, const FVector2<T>& b);
	// Returns a vector with all its components clamped to the given min and max values
	static FVector2<T> Clamp(FVector2<T>& rValue, const FVector2<T>& Min, const FVector2<T>& Max);
	// Returns the normalized input vector
	static FVector2<T> Normalize(const FVector2<T>& v);
	// Returns the normalized input vector with zero-length safe check
	static FVector2<T> NormalizeSafe(const FVector2<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns the reflected input vector around the given normal vector
	static FVector2<T> Reflect(const FVector2<T>& Input, const FVector2<T>& Normal);
	// Returns the projection of a vector on another vector
	static FVector2<T> Project(const FVector2<T>& Input, const FVector2<T>& Vector);

public:
	T x,y;
};

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::Normalize()
{
	const T Length = (T)FMath::Sqrt(x * x + y * y);
	F_ASSERT(Length > 0);

	const T LengthRcp = FMath::Rcp(Length);
	x *= LengthRcp;
	y *= LengthRcp;

	return Length;
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::NormalizeSafe(T Epsilon)
{
	const T Length = (T)FMath::Sqrt(x * x + y * y);
	if (Length > Epsilon)
	{
		const T LengthRcp = FMath::Rcp(Length);
		x *= LengthRcp;
		y *= LengthRcp;
	}

	return Length;
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector2<T>::Dot(const FVector2<T>& a, const FVector2<T>& b)
{
	return a.x*b.x + a.y*b.y;
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Clamp(FVector2<T>& rValue, const FVector2<T>& Min, const FVector2<T>& Max)
{
	return FVector2<T>(FClamp(rValue.x, Min.x, Max.x), FClamp(rValue.y, Min.y, Max.y));
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Normalize(const FVector2<T>& v)
{
	FVector2<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::NormalizeSafe(const FVector2<T>& v, T Epsilon)
{
	FVector2<T> Copy(v);
	Copy.NormalizeSafe(Epsilon);
	return Copy;
}

// ----------------------------------------------------------------
// Function:	Reflect
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Reflect(const FVector2<T>& Input, const FVector2<T>& Normal)
{
	F_ASSERT_MSG(Normal.IsNormalized(), "Normal not normalized");
	return Input - T(2) * Normal * FVector2<T>::Dot(Input, Normal);
}

// ----------------------------------------------------------------
// Function:	Project
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector2<T> FVector2<T>::Project(const FVector2<T>& Input, const FVector2<T>& Normal)
{
	F_ASSERT_MSG(Normal.IsNormalized(), "Normal not normalized");
	return Normal * FVector2<T>::Dot(Input, Normal);
}

// Type definitions for common vector types using GLSL style names
using vec2 = FVector2<fp32>;
using ivec2 = FVector2<int32>;
