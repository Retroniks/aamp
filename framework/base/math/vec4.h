// ----------------------------------------------------------------
// File: vec4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/stream.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/cpu/v128util.h>
#include "vec3.h"

// ----------------------------------------------------------------
// Class:		FVector4
// Description: 4-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class F_ALIGN(16) FVector4
{
public:
	// Construct a zero vector
	F_FORCEINLINE FVector4() { x = y = z = w = 0;  }
	// Construct from three scalars representing x, y, z and w is set to 1
	F_FORCEINLINE FVector4(T a, T b, T c) { x = a; y = b; z = c; w = 1; }
	// Construct from four scalars representing x, y, z, w
	F_FORCEINLINE FVector4(T a, T b, T c, T d) { x = a; y = b; z = c; w = d; }
	// Construct from a SIMD vector
	F_FORCEINLINE FVector4(v128 a) { v = a; }
	// Construct a copy of another vector
	F_FORCEINLINE FVector4(const FVector4<T>& a) { x = a.x; y = a.y; z = a.z; w = a.w; }
	// Construct from a scalar representing all componenets
	F_FORCEINLINE explicit FVector4(T a) { x = a; y = a; z = a; w = a; }
	// Construct from a pointer to four scalars
	F_FORCEINLINE explicit FVector4(T* p) { x = *p++; y = *p++; z = *p++; w = *p; }
	// Constrcut from a 3-dimensional vector representing x, y, z and a scalar representing w
	F_FORCEINLINE explicit FVector4(const FVector3<T>& xyz, T w = 1) { x = xyz.x; y = xyz.y; z = xyz.z; this->w = w; }
	// Typecast a vector of another type
	template <typename T2> explicit F_FORCEINLINE FVector4(const FVector4<T2>& a) { x = (T)a.x; y = (T)a.y; z = (T)a.z; w = (T)a.w; }

	// operator -
	F_FORCEINLINE FVector4<T> operator - () const { return FVector4(-x, -y, -z, -w); }
	// operator +
	F_FORCEINLINE FVector4<T> operator + (const FVector4<T>& a) const { return FVector4(x + a.x, y + a.y, z + a.z, w + a.w); }
	// operator -
	F_FORCEINLINE FVector4<T> operator - (const FVector4<T>& a) const { return FVector4(x - a.x, y - a.y, z - a.z, w - a.w); }
	// operator *
	F_FORCEINLINE FVector4<T> operator * (const FVector4<T>& a) const { return FVector4(x * a.x, y * a.y, z * a.z, w * a.w); }
	// operator /
	F_FORCEINLINE FVector4<T> operator / (const FVector4<T>& a) const { return FVector4(x / a.x, y / a.y, z / a.z, w / a.w); }
	// operator +=
	F_FORCEINLINE void operator += (const FVector4<T>& a) { x += a.x; y += a.y; z += a.z; w += a.w; }
	// operator -=
	F_FORCEINLINE void operator -= (const FVector4<T>& a) { x -= a.x; y -= a.y; z -= a.z; w -= a.w; }
	// operator *=
	F_FORCEINLINE void operator *= (const FVector4<T>& a) { x *= a.x; y *= a.y; z *= a.z; w *= a.w; }
	// operator *=
	F_FORCEINLINE void operator *= (T a) { x *= a; y *= a; z *= a; w *= a; }
	// operator /=
	F_FORCEINLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; w *= Rcp; }
	// operator ==
	F_FORCEINLINE bool operator == (const FVector4<T>& a) const { return (x == a.x && y == a.y && z == a.z && w == a.w); }
	// operator !=
	F_FORCEINLINE bool operator != (const FVector4<T>& a) const { return (x != a.x || y != a.y || z != a.z || w != a.w); }
	// operator =
	F_FORCEINLINE const FVector4<T>& operator = (const FVector4<T>& a) { x = a.x; y = a.y; z = a.z; w = a.w; return *this; }
	// operator []
	F_FORCEINLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
	// operator []
	F_FORCEINLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
	// operator v128
	F_FORCEINLINE operator v128 () const { return v; }
	// operator *
	F_FORCEINLINE friend FVector4<T> operator * (const FVector4<T>& a, const T& b) { return FVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
	// operator *
	F_FORCEINLINE friend FVector4<T> operator * (const T& b, const FVector4<T>& a) { return FVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
	// operator /
	F_FORCEINLINE friend FVector4<T> operator / (const FVector4<T>& a, const T& b) { return FVector4(a.x / b, a.y / b, a.z / b, a.w / b); }

	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FVector4<T>& v) { return s >> v.x >> v.y >> v.z >> v.w; }
	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FVector4<T>& v) { return s << v.x << v.y << v.z << v.w; }

	// Set the xyz components
	void SetXYZ(const FVector3<T>& xyz) { x = xyz.x; y = xyz.y; z = xyz.z; }
	// Returns the xyz components
	FVector3<T> GetXYZ() const { return FVector3<T>(x, y, z); }

	// Normalize xyz and return the previous length
	F_FORCEINLINE T Normalize3();
	// Divide by w
	F_FORCEINLINE void NormalizeW();

	// Returns the dot product
	F_FORCEINLINE static T Dot4(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the dot product of the x,y,z components only
	F_FORCEINLINE static T Dot3(const FVector4<T>& a, const FVector3<T>& b);
	// Returns the dot product of the x,y,z components only
	F_FORCEINLINE static T Dot3(const FVector4<T>& a, const FVector4<T>& b);
	// Clamp all components to the specified min and max values
	F_FORCEINLINE static FVector4<T> Clamp(FVector4<T>& rValue, const FVector4<T>& Min, const FVector4<T>& Max);
	// Returns the normalized xyz input vector
	F_FORCEINLINE static FVector4<T> Normalize3(const FVector4<T>& v);
	// Returns the input vector divided by w
	F_FORCEINLINE static FVector4<T> NormalizeW(const FVector4<T>& v);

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
// Function:	Normalize3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector4<T>::Normalize3()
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
// Function:	NormalizeW
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVector4<T>::NormalizeW()
{
	F_ASSERT(w != 0);

	const T WRcp = FMath::Rcp(w);
	x *= WRcp;
	y *= WRcp;
	z *= WRcp;
	w = 1;
}

// ----------------------------------------------------------------
// Function:	Dot4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector4<T>::Dot4(const FVector4<T>& a, const FVector4<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector4<T>::Dot3(const FVector4<T>& a, const FVector3<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T FVector4<T>::Dot3(const FVector4<T>& a, const FVector4<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector4<T> FVector4<T>::Clamp(FVector4<T>& rValue, const FVector4<T>& Min, const FVector4<T>& Max)
{
	return FVector4<T>(FClamp(rValue.x, Min.x, Max.x), FClamp(rValue.y, Min.y, Max.y), FClamp(rValue.z, Min.z, Max.z), FClamp(rValue.w, Min.w, Max.w));
}

// ----------------------------------------------------------------
// Function:	Normalize3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector4<T> FVector4<T>::Normalize3(const FVector4<T>& v)
{
	FVector4<T> Copy(v);
	Copy.Normalize3();
	return Copy;
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVector4<T> FVector4<T>::NormalizeW(const FVector4<T>& v)
{
	FVector4<T> Copy(v);
	Copy.NormalizeW();
	return Copy;
}

// Type definitions
typedef FVector4<fp32>	vec4;
typedef FVector4<fp64>	dvec4;
typedef FVector4<int32>	ivec4;
typedef FVector4<int8>	bvec4;
typedef FVector4<uint8>	ubvec4;
