// ----------------------------------------------------------------
// File: vec3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/stream.h>
#include "math.h"

// ----------------------------------------------------------------
// Class:		FVector3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FVector3
{
public:
	F_FORCEINLINE FVector3() { x = y = z = 0; }
	F_FORCEINLINE FVector3(T a, T b, T c) { x = a; y = b; z = c; }
	F_FORCEINLINE FVector3(const FVector3& a) { x = a.x; y = a.y; z = a.z; }
	F_FORCEINLINE explicit FVector3(T a) { x = a; y = a; z = a; }
	F_FORCEINLINE explicit FVector3(T* p) { x = *p++; y = *p++; z = *p; }
	template <class T2> explicit FVector3(const FVector3<T2>& a) { x = (T)a.x; y = (T)a.y; z = (T)a.z; }

	F_FORCEINLINE bool operator == (const FVector3& a) const { return (x == a.x && y == a.y && z == a.z); }
	F_FORCEINLINE bool operator != (const FVector3& a) const { return (x != a.x || y != a.y || z != a.z); }
	F_FORCEINLINE void operator += (const FVector3& a) { x += a.x; y += a.y; z += a.z; }
	F_FORCEINLINE void operator -= (const FVector3& a) { x -= a.x; y -= a.y; z -= a.z; }
	F_FORCEINLINE void operator *= (T a) { x *= a; y *= a; z *= a; }
	F_FORCEINLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; }
	F_FORCEINLINE const FVector3& operator =  (const FVector3& a) { x = a.x; y = a.y; z = a.z; return *this; }

	F_FORCEINLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 3); return *(&x + i);  }
	F_FORCEINLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 3); return *(&x + i);  }

	FVector3 operator - () const { return FVector3(-x, -y, -z); }
	FVector3 operator + (const FVector3& a) const { return FVector3(x + a.x, y + a.y, z + a.z); }
	FVector3 operator - (const FVector3& a) const { return FVector3(x - a.x, y - a.y, z - a.z); }
	FVector3 operator * (const FVector3& a) const { return FVector3(x * a.x, y - a.y, z * a.z); }
	FVector3 operator / (const FVector3& a) const { return FVector3(x / a.x, y / a.y, z / a.z); }

	friend FVector3 operator * (const FVector3& a, const T& b) { return FVector3(a.x * b, a.y * b, a.z * b); }
	friend FVector3 operator * (const T& b, const FVector3& a) { return FVector3(a.x * b, a.y * b, a.z * b); }
	friend FVector3 operator / (const FVector3& a, const T& b) { return FVector3(a.x / b, a.y / b, a.z / b); }
	friend FVector3 operator / (const T& b, const FVector3& a) { return FVector3(b / a.x, b / a.y, b / a.z); }
	friend FInputStream& operator >> (FInputStream& s, FVector3& v) { return s >> v.x >> v.y >> v.z; }
	friend FOutputStream& operator << (FOutputStream& s, const FVector3& v)	{ return s << v.x << v.y << v.z; }

	void ComponentMult(const FVector3& a) { x *= a.x; y *= a.y; z *= a.z; }

	T GetLength() const	{ return (T)FMath::Sqrt(x * x + y * y + z * z); }
	T GetLengthSqr() const	{ return x * x + y * y + z * z; }
	T GetDistanceTo(const FVector3& Other) const { return (*this - Other).GetLength(); }
	T GetDistanceToSqr(const FVector3& Other) const	{ return (*this - Other).GetLengthSqr(); }
	void Normalize();
	void NormalizeSafe();

	bool IsNormalized() const { return FMath::Abs(GetLengthSqr() - 1) < 0.001f; }
	bool IsOrthogonal(const FVector3& v) const { return FMath::Abs(Dot(*this, v)) < 0.001f; }

public:
	T x,y,z;
};

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVector3<T>::Normalize()
{
	T Length = (T)FMath::Sqrt(x * x + y * y + z * z);
	F_ASSERT(Length > 0);

	T LengthRcp = 1 / Length;
	x *= LengthRcp;
	y *= LengthRcp;
	z *= LengthRcp;
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVector3<T>::NormalizeSafe()
{
	T Length = (T)FMath::Sqrt(x * x + y * y + z * z);

	if (Length > 1e-8f)
	{
		T LengthRcp = 1 / Length;
		x *= LengthRcp;
		y *= LengthRcp;
		z *= LengthRcp;
	}
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE FVector3<T> Normalize(const FVector3<T>& v)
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
F_FORCEINLINE FVector3<T> NormalizeSafe(const FVector3<T>& v)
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
FVector3<T> OrthoNormalize(const FVector3<T>& Input, const FVector3<T>& Reference)
{
	// Gram-Schmidt orthogonalization
	return NormalizeSafe(Input - Reference * Dot(Input, Reference));
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE T Dot(const FVector3<T>& a, const FVector3<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Cross
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE FVector3<T> Cross(const FVector3<T>& a, const FVector3<T>& b)
{
	return FVector3<T>(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}

// ----------------------------------------------------------------
// Function:	ProjectVector
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector3<T> ProjectVector(const FVector3<T>& a, const FVector3<T>& b)
{
	F_ASSERT2(b.IsNormalized(), "Vector not normalized");
	return a * Dot(a, b);
}

// ----------------------------------------------------------------
// Function:	ProjectPlane
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void ProjectPlane(const FVector3<T>& v, const FVector3<T>& n)
{
	return v - n * Dot(v, n);
}

// ----------------------------------------------------------------
// Function:	Reflect
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void Reflect(const FVector3<T>& v, const FVector3<T>& n)
{
	return v - 2 * n * Dot(v, n);
}

// Type definitions
typedef FVector3<fp32>	vec3;
typedef FVector3<fp64>	dvec3;
typedef FVector3<int32>	ivec3;
typedef FVector3<int8>	bvec3;
typedef FVector3<uint8>	ubvec3;
