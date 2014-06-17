// ----------------------------------------------------------------
// File: vec4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/libc.h>
#include <framework/base/io/stream.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/cpu/v128util.h>
#include "vec3.h"

// ----------------------------------------------------------------
// Class:		FVector4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class F_ALIGN(16) FVector4
{
public:
	// Construct a zero vector
	F_FORCEINLINE FVector4() { x = y = z = w = 0;  }
	// Construct from a scalar setting all components this value
	F_FORCEINLINE FVector4(T a) { x = a; y = a; z = a; w = a; }
	// Construct from a SIMD vector
	F_FORCEINLINE FVector4(v128 a) { v = a; }
	// Construct a copy of another vector
	F_FORCEINLINE FVector4(const FVector4& a) { x = a.x; y = a.y; z = a.z; w = a.w; }
	// Construct from three scalars representing x, y, z
	F_FORCEINLINE FVector4(T a, T b, T c) { x = a; y = b; z = c; w = 1; }
	// Construct from four scalars representing x, y, z, w
	F_FORCEINLINE FVector4(T a, T b, T c, T d) { x = a; y = b; z = c; w = d; }
	// Construct from a pointer to four scalars
	F_FORCEINLINE explicit FVector4(T* p) { x = *p++; y = *p++; z = *p++; w = *p; }
	// Constrcut from a 3-dimensional vector and a scalar
	F_FORCEINLINE explicit FVector4(const FVector3<T>& xyz, T w = 1) { x = xyz.x; y = xyz.y; z = xyz.z; this->w = w; }
	// Construct from a plane of another type
	template <class T2> explicit FVector4(const FVector4<T2>& a) { x = (T)a.x; y = (T)a.y; z = (T)a.z; w = (T)a.w; }

	// operator -
	F_FORCEINLINE FVector4 operator - () const { return FVector4(-x, -y, -z, -w); }
	// operator +
	F_FORCEINLINE FVector4 operator + (const FVector4& a) const { return FVector4(x + a.x, y + a.y, z + a.z, w + a.w); }
	// operator +
	F_FORCEINLINE FVector4 operator - (const FVector4& a) const { return FVector4(x - a.x, y - a.y, z - a.z, w - a.w); }
	// operator *
	F_FORCEINLINE FVector4 operator * (const FVector4& a) const { return FVector4(x * a.x, y - a.y, z * a.z, w * a.w); }
	// operator /
	F_FORCEINLINE FVector4 operator / (const FVector4& a) const { return FVector4(x / a.x, y / a.y, z / a.z, w / a.w); }
	// operator +=
	F_FORCEINLINE void operator += (const FVector4& a) { x += a.x; y += a.y; z += a.z; w += a.w; }
	// operator -=
	F_FORCEINLINE void operator -= (const FVector4& a) { x -= a.x; y -= a.y; z -= a.z; w -= a.w; }
	// operator *=
	F_FORCEINLINE void operator *= (T a) { x *= a; y *= a; z *= a; w *= a; }
	// operator /=
	F_FORCEINLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; w *= Rcp; }
	// operator ==
	F_FORCEINLINE bool operator == (const FVector4& a) const { return (x == a.x && y == a.y && z == a.z && w == a.w); }
	// operator !=
	F_FORCEINLINE bool operator != (const FVector4& a) const { return (x != a.x || y != a.y || z != a.z || w != a.w); }
	// operator =
	F_FORCEINLINE const FVector4& operator = (const FVector4& a) { x = a.x; y = a.y; z = a.z; w = a.w; return *this; }
	// operator []
	F_FORCEINLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
	// operator []
	F_FORCEINLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }

	friend FVector4 operator * (const FVector4& a, const T& b) { return FVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
	friend FVector4 operator * (const T& b, const FVector4& a) { return FVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
	friend FVector4 operator / (const FVector4& a, const T& b) { return FVector4(a.x / b, a.y / b, a.z / b, a.w / b); }
	friend FInputStream& operator >> (FInputStream& s, FVector4& v) { return s >> v.x >> v.y >> v.z >> v.w; }
	friend FOutputStream& operator << (FOutputStream& s, const FVector4& v) { return s << v.x << v.y << v.z << v.w; }

	void SetXYZ(const FVector3<T>& xyz) { x = xyz.x; y = xyz.y; z = xyz.z; }
	FVector3<T> GetXYZ() const { return FVector3<T>(x, y, z); }
	T GetLength() const { return (T)FSquareRoot(x * x + y * y + z * z + w * w); }
	T GetLengthSqr() const { return x * x + y * y + z * z + w * w; }
	void Normalize();
	inline void NormalizeW();
																		  
	bool IsNormalized() const { return FMath::Abs(GetLengthSqr() - 1) < 0.001f; }

public:
	union
	{
		struct 
		{
			T x,y,z,w;
		};
		v128 v;
	};
};

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVector4<T>::Normalize()
{
	T Length = (T)FMath::Sqrt(x * x + y * y + z * z);
	F_ASSERT(Length > 0);

	T LengthRcp = 1 / Length;
	x *= LengthRcp;
	y *= LengthRcp;
	z *= LengthRcp;
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVector4<T>::NormalizeW()
{
	F_ASSERT(w != 0);

	T WRcp = 1 / w;
	x *= WRcp;
	y *= WRcp;
	z *= WRcp;
	w = 1;
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description: N/A
// ----------------------------------------------------------------
template <>
F_FORCEINLINE void FVector4<fp32>::NormalizeW()
{
	v = v128_NormalizeW(v);
}

// ----------------------------------------------------------------
// Function:	Normalize
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE FVector4<T> Normalize(const FVector4<T> &v)
{
	FVector4<T> Copy(v);
	Copy.Normalize();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	Dot
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_FORCEINLINE T Dot(const FVector4<T> &a, const FVector4<T> &b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
}

// Type definitions
typedef FVector4<fp32>	vec4;
typedef FVector4<fp64>	dvec4;
typedef FVector4<int32>	ivec4;
typedef FVector4<int8>	bvec4;
typedef FVector4<uint8>	ubvec4;
