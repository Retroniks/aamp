// ----------------------------------------------------------------
// File: vec2.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/stream.h> // TODO: move all serialize functions to a seperate file

// ----------------------------------------------------------------
// Class:		FVector2
// Description: 2-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class FVector2
{
public:
	// Construct a zero vector
	F_FORCEINLINE FVector2() { x = y = 0; }
	// Construct from two scalars representing x, y
	F_FORCEINLINE FVector2(T a, T b) { x = a; y = b; }
	// Construct a copy of another vector
	F_FORCEINLINE FVector2(const FVector2<T>& a) { x = a.x; y = a.y; }
	// Construct from a scalar representing all componenets
	F_FORCEINLINE explicit FVector2(T a) { x = a; y = a; }
	// Construct from a pointer to two scalars
	F_FORCEINLINE explicit FVector2(T* p) { x = *p++; y = *p; }
	// Typecast a vector of another type
	template <typename T2> explicit F_FORCEINLINE FVector2(const FVector2<T2>& a) { x = (T)a.x; y = (T)a.y; }

	// operator -
	F_FORCEINLINE FVector2<T> operator - () const { return FVector2(-x, -y); }
	// operator +
	F_FORCEINLINE FVector2<T> operator + (const FVector2<T>& a) const { return FVector2(x + a.x, y + a.y); }
	// operator -
	F_FORCEINLINE FVector2<T> operator - (const FVector2<T>& a) const { return FVector2(x - a.x, y - a.y); }
	// operator *
	F_FORCEINLINE FVector2<T> operator * (const FVector2<T>& a) const { return FVector2(x * a.x, y * a.y); }
	// operator /
	F_FORCEINLINE FVector2<T> operator / (const FVector2<T>& a) const { return FVector2(x / a.x, y / a.y); }
	// operator +=
	F_FORCEINLINE void operator += (const FVector2<T>& a) { x += a.x; y += a.y; }
	// operator -=
	F_FORCEINLINE void operator -= (const FVector2<T>& a) { x -= a.x; y -= a.y; }
	// operator *=
	F_FORCEINLINE void operator *= (const FVector2<T>& a) { x *= a.x; y *= a.y; }
	// operator *=
	F_FORCEINLINE void operator *= (T a) { x *= a; y *= a; }
	// operator /=
	F_FORCEINLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; }
	// operator ==
	F_FORCEINLINE bool operator == (const FVector2<T>& a) const { return (x == a.x && y == a.y); }
	// operator !=
	F_FORCEINLINE bool operator != (const FVector2<T>& a) const { return (x != a.x || y != a.y); }
	// operator =
	F_FORCEINLINE const FVector2<T>& operator = (const FVector2<T>& a) { x = a.x; y = a.y; return *this; }
	// operator []
	F_FORCEINLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
	// operator []
	F_FORCEINLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 2); return *(&x + i);  }
	// operator *
	F_FORCEINLINE friend FVector2<T> operator * (const FVector2<T>& a, const T& b) { return FVector2(a.x * b, a.y * b); }
	// operator *
	F_FORCEINLINE friend FVector2<T> operator * (const T& b, const FVector2<T>& a) { return FVector2(a.x * b, a.y * b); }
	// operator /
	F_FORCEINLINE friend FVector2<T> operator / (const FVector2<T>& a, const T& b) { return FVector2(a.x / b, a.y / b); }
	
	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FVector2<T>& v) { return s >> v.x >> v.y; }
	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FVector2<T>& v) { return s << v.x << v.y; }

	// Returns the length/magnitude of this vector
	T GetLength() const { return (T)FMath::Sqrt(x * x + y * y); }
	// Returns the squared length/magnitude of this vector
	T GetLengthSqr() const { return x * x + y * y; }
	// Returns the distance from this point to another point
	T GetDistance(const FVector2<T>& Other) const { return (*this - Other).GetLength(); }
	// Returns the squared distance from this point to another point
	T GetDistanceSqr(const FVector2<T>& Other) const { return (*this - Other).GetLengthSqr(); }
	// Returns the reciprocal of all components
	FVector2<T> GetReciprocal() const { return FVector2(FMath::Rcp(x), FMath::Rcp(y)); }
	// Returns true if this vector is considered normalized
	bool IsNormalized() const { return FMath::Abs(GetLengthSqr() - 1) < 0.001f; }
   	// Returns true if this vector is considered orthagonal to the other given vector
	bool IsOrthogonal(const FVector2<T>& v) const { return FMath::Abs(Dot(*this, v)) < 0.001f; }

	// Component-wise multiplication
	void ComponentMultiply(const FVector2<T>& a) { x *= a.x; y *= a.y; }
	// Normalize and return the previous length
	T Normalize();
	// Normalize with zero-length safe check and return the previous length
	T NormalizeSafe();

	// Returns the dot product
	F_FORCEINLINE static T Dot(const FVector2<T>& a, const FVector2<T>& b);
	// Returns a vector with all its components clamped to the given min and max values
	F_FORCEINLINE static FVector2<T> Clamp(FVector2<T>& rValue, const FVector2<T>& Min, const FVector2<T>& Max);
	// Returns the normalized input vector
	static FVector2<T> Normalize(const FVector2<T>& v);
	// Returns the normalized input vector with zero-length safe check
	static FVector2<T> NormalizeSafe(const FVector2<T>& v);
	// Returns the reflected input vector around the given normal vector
	static FVector2<T> Reflect(const FVector2<T>& Input, const FVector2<T>& Normal);
	// Returns the projection of a vector on another vector
	static FVector2<T> ProjectOnVector(const FVector2<T>& Input, const FVector2<T>& Vector);
	// Returns the projection of a vector on a plane
	static FVector2<T> ProjectOnPlane(const FVector2<T>& Input, const FVector2<T>& Normal);

public:
	T x,y;
};

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector2<T>::Normalize()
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
T FVector2<T>::NormalizeSafe()
{
	const T Length = (T)FMath::Sqrt(x * x + y * y);
	if (Length > (T)1e-8)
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
T FVector2<T>::Dot(const FVector2<T>& a, const FVector2<T>& b)
{
	return a.x*b.x + a.y*b.y;
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> FVector2<T>::Clamp(FVector2<T>& rValue, const FVector2<T>& Min, const FVector2<T>& Max)
{
	return FVector2<T>(FClamp(rValue.x, Min.x, Max.x), FClamp(rValue.y, Min.y, Max.y));
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> FVector2<T>::Normalize(const FVector2<T>& v)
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
FVector2<T> FVector2<T>::NormalizeSafe(const FVector2<T>& v)
{
	FVector2<T> Copy(v);
	Copy.NormalizeSafe();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	Reflect
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> FVector2<T>::Reflect(const FVector2<T>& Input, const FVector2<T>& Normal)
{
	return Input - 2 * Normal * FVector2<T>::Dot(Input, Normal);
}

// ----------------------------------------------------------------
// Function:	ProjectOnVector
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> FVector2<T>::ProjectOnVector(const FVector2<T>& Input, const FVector2<T>& Vector)
{
	F_ASSERT2(Vector.IsNormalized(), "Vector not normalized");
	return Input * FVector2<T>::Dot(Input, Vector);
}

// ----------------------------------------------------------------
// Function:	ProjectOnPlane
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> FVector2<T>::ProjectOnPlane(const FVector2<T>& Input, const FVector2<T>& Normal)
{
	return Input - Normal * FVector2<T>::Dot(Input, Normal);
}

// Type definitions
typedef FVector2<fp32>	vec2;
typedef FVector2<fp64>	dvec2;
typedef FVector2<int32>	ivec2;
typedef FVector2<int8>	bvec2;
typedef FVector2<uint8>	ubvec2;
