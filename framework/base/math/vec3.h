// ----------------------------------------------------------------
// File: vec3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/stream.h>
#include "math.h"

// ----------------------------------------------------------------
// Class:		FVector3
// Description: 3-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class FVector3
{
public:
	// Construct a zero vector
	F_FORCEINLINE FVector3() { x = y = z = 0; }
	// Construct from three scalars representing x, y, z
	F_FORCEINLINE FVector3(T a, T b, T c) { x = a; y = b; z = c; }
	// Construct a copy of another vector
	F_FORCEINLINE FVector3(const FVector3<T>& a) { x = a.x; y = a.y; z = a.z; }
	// Construct from a scalar representing all componenets
	F_FORCEINLINE explicit FVector3(T a) { x = a; y = a; z = a; }
	// Construct from a pointer to three scalars
	F_FORCEINLINE explicit FVector3(T* p) { x = *p++; y = *p++; z = *p; }
	// Typecast a vector of another type
	template <typename T2> explicit F_FORCEINLINE FVector3(const FVector3<T2>& a) { x = (T)a.x; y = (T)a.y; z = (T)a.z; }

	// operator -
	F_FORCEINLINE FVector3<T> operator - () const { return FVector3(-x, -y, -z); }
	// operator +
	F_FORCEINLINE FVector3<T> operator + (const FVector3<T>& a) const { return FVector3(x + a.x, y + a.y, z + a.z); }
	// operator -
	F_FORCEINLINE FVector3<T> operator - (const FVector3<T>& a) const { return FVector3(x - a.x, y - a.y, z - a.z); }
	// operator *
	F_FORCEINLINE FVector3<T> operator * (const FVector3<T>& a) const { return FVector3(x * a.x, y * a.y, z * a.z); }
	// operator /
	F_FORCEINLINE FVector3<T> operator / (const FVector3<T>& a) const { return FVector3(x / a.x, y / a.y, z / a.z); }
	// operator +=
	F_FORCEINLINE void operator += (const FVector3<T>& a) { x += a.x; y += a.y; z += a.z; }
	// operator -=
	F_FORCEINLINE void operator -= (const FVector3<T>& a) { x -= a.x; y -= a.y; z -= a.z; }
	// operator *=
	F_FORCEINLINE void operator *= (const FVector3<T>& a) { x *= a.x; y *= a.y; z *= a.z; }
	// operator *=
	F_FORCEINLINE void operator *= (T a) { x *= a; y *= a; z *= a; }
	// operator /=
	F_FORCEINLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; }
	// operator ==
	F_FORCEINLINE bool operator == (const FVector3<T>& a) const { return (x == a.x && y == a.y && z == a.z); }
	// operator !=
	F_FORCEINLINE bool operator != (const FVector3<T>& a) const { return (x != a.x || y != a.y || z != a.z); }
	// operator =
	F_FORCEINLINE const FVector3<T>& operator = (const FVector3<T>& a) { x = a.x; y = a.y; z = a.z; return *this; }
	// operator []
	F_FORCEINLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 3); return *(&x + i);  }
	// operator []
	F_FORCEINLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 3); return *(&x + i);  }
	// operator *
	F_FORCEINLINE friend FVector3<T> operator * (const FVector3<T>& a, const T& b) { return FVector3(a.x * b, a.y * b, a.z * b); }
	// operator *
	F_FORCEINLINE friend FVector3<T> operator * (const T& b, const FVector3<T>& a) { return FVector3(a.x * b, a.y * b, a.z * b); }
	// operator /
	F_FORCEINLINE friend FVector3<T> operator / (const FVector3<T>& a, const T& b) { return FVector3(a.x / b, a.y / b, a.z / b); }
	
	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FVector3<T>& v) { return s >> v.x >> v.y >> v.z; }
	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FVector3<T>& v) { return s << v.x << v.y << v.z; }

	// Returns the length/magnitude of this vector
	T GetLength() const	{ return (T)FMath::Sqrt(x * x + y * y + z * z); }
	// Returns the squared length/magnitude of this vector
	T GetLengthSqr() const	{ return x * x + y * y + z * z; }
	// Returns the distance from this point to another point
	T GetDistanceTo(const FVector3<T>& Other) const { return (*this - Other).GetLength(); }
	// Returns the squared distance from this point to another point
	T GetDistanceToSqr(const FVector3<T>& Other) const	{ return (*this - Other).GetLengthSqr(); }
	// Returns the reciprocal of all components
	FVector3<T> GetReciprocal() const { return FVector3(FMath::Rcp(x), FMath::Rcp(y), FMath::Rcp(z)); }
	// Returns true if this vector is considered normalized
	bool IsNormalized() const { return FMath::Abs(GetLengthSqr() - 1) < 0.001f; }
	// Returns true if this vector is considered orthagonal to the other given vector
	bool IsOrthogonal(const FVector3<T>& v) const { return FMath::Abs(Dot(*this, v)) < 0.001f; }

	// Normalize and return the previous length
	T Normalize();
	// Normalize with zero-length safe check and return the previous length
	T NormalizeSafe();

	// Returns the dot product
	F_FORCEINLINE static T Dot(const FVector3<T>& a, const FVector3<T>& b);
	// Returns the cross product
	F_FORCEINLINE static FVector3<T> Cross(const FVector3<T>& a, const FVector3<T>& b);
	// Returns a vector with all its components clamped to the given min and max values
	F_FORCEINLINE static FVector3<T> Clamp(FVector3<T>& rValue, const FVector3<T>& Min, const FVector3<T>& Max);
	// Returns the normalized input vector
	static FVector3<T> Normalize(const FVector3<T>& v);
	// Returns the normalized input vector with zero-length safe check
	static FVector3<T> NormalizeSafe(const FVector3<T>& v);
	// Returns a normalized input vector orthagonal to reference vector
	static FVector3<T> OrthoNormalize(const FVector3<T>& Input, const FVector3<T>& Reference);
	// Returns the reflected input vector around the given normal vector
	static FVector3<T> Reflect(const FVector3<T>& Input, const FVector3<T>& Normal);
	// Returns the projection of a vector on another vector
	static FVector3<T> ProjectOnVector(const FVector3<T>& Input, const FVector3<T>& Onto);
	// Returns the projection of a vector on a plane
	static FVector3<T> ProjectOnPlane(const FVector3<T>& Input, const FVector3<T>& Normal);

public:
	T x,y,z;
};

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector3<T>::Normalize()
{
	const T Length = (T)FMath::Sqrt(x * x + y * y + z * z);
	F_ASSERT(Length > 0);

	const T LengthRcp = FMath::Rcp(Length);
	x *= LengthRcp;
	y *= LengthRcp;
	z *= LengthRcp;

	return Length;
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector3<T>::NormalizeSafe()
{
	const T Length = (T)FMath::Sqrt(x * x + y * y + z * z);
	if (Length > (T)1e-8)
	{
		const T LengthRcp = FMath::Rcp(Length);
		x *= LengthRcp;
		y *= LengthRcp;
		z *= LengthRcp;
	}

	return Length;
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector3<T>::Dot(const FVector3<T>& a, const FVector3<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Cross
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::Cross(const FVector3<T>& a, const FVector3<T>& b)
{
	return FVector3<T>(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::Clamp(FVector3<T>& rValue, const FVector3<T>& Min, const FVector3<T>& Max)
{
	return FVector3<T>(FClamp(rValue.x, Min.x, Max.x), FClamp(rValue.y, Min.y, Max.y), FClamp(rValue.z, Min.z, Max.z));
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::Normalize(const FVector3<T>& v)
{
	FVector3<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::NormalizeSafe(const FVector3<T>& v)
{
	FVector3<T> Copy(v);
	Copy.NormalizeSafe();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	OrthoNormalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::OrthoNormalize(const FVector3<T>& Input, const FVector3<T>& Reference)
{
	// Gram-Schmidt orthogonalization
	return NormalizeSafe(Input - Reference * FVector3<T>::Dot(Input, Reference));
}

// ----------------------------------------------------------------
// Function:	Reflect
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::Reflect(const FVector3<T>& Input, const FVector3<T>& Normal)
{
	return Input - 2 * Normal * FVector3<T>::Dot(Input, Normal);
}

// ----------------------------------------------------------------
// Function:	ProjectOnVector
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::ProjectOnVector(const FVector3<T>& Input, const FVector3<T>& Vector)
{
	F_ASSERT2(Vector.IsNormalized(), "Vector not normalized");
	return Input * FVector3<T>::Dot(Input, Vector);
}

// ----------------------------------------------------------------
// Function:	ProjectOnPlane
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> FVector3<T>::ProjectOnPlane(const FVector3<T>& Input, const FVector3<T>& Normal)
{
	return Input - Normal * FVector3<T>::Dot(Input, Normal);
}

// Type definitions
typedef FVector3<fp32>	vec3;
typedef FVector3<fp64>	dvec3;
typedef FVector3<int32>	ivec3;
typedef FVector3<int8>	bvec3;
typedef FVector3<uint8>	ubvec3;
