// ----------------------------------------------------------------
// File: vec4.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <type_traits>
#include <framework/base/cpu/v128.h>
#include <framework/base/cpu/v128util.h>
#include "numericlimits.h"
#include "vec3.h"

// ----------------------------------------------------------------
// Namespace:	FVector4Internal
// Description: N/A
// ----------------------------------------------------------------
namespace FVector4Internal
{
	// Check if type supports SIMD operations
	template <typename T>
	constexpr bool bSupportsSIMD = std::is_same_v<T, float32> || std::is_same_v<T, int32>;

	// ----------------------------------------------------------------
	// Class:		LStorage
	// Description: Basic storage class
	// ----------------------------------------------------------------
	template <typename T, bool bSupportsSIMD>
	struct LStorage
	{
		constexpr LStorage() : x(0), y(0), z(0), w(0) {}
		constexpr LStorage(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}

		T x, y, z, w;
	};

	// ----------------------------------------------------------------
	// Class:		LStorage
	// Description: Storage class with SIMD support
	// ----------------------------------------------------------------
	template <typename T>
	struct alignas(16) LStorage<T, true>
	{
		constexpr LStorage() : x(0), y(0), z(0), w(0) {}
		constexpr LStorage(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}

		union
		{
			struct
			{
				T x, y, z, w;
			};
			v128 v;
		};
	};
}

// ----------------------------------------------------------------
// Class:		FVector4
// Description: 4-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class FVector4 : public FVector4Internal::LStorage<T, FVector4Internal::bSupportsSIMD<T>>
{
	using LStorageClass = FVector4Internal::LStorage<T, FVector4Internal::bSupportsSIMD<T>>;

public:
	using LStorageClass::x;
	using LStorageClass::y;
	using LStorageClass::z;
	using LStorageClass::w;

	// Construct a zero vector
	F_INLINE constexpr FVector4() : LStorageClass(0, 0, 0, 0) {}
	// Construct from three scalars representing x, y, z and w is set to 1
	F_INLINE constexpr FVector4(T a, T b, T c) : LStorageClass(a, b, c, 1) {}
	// Construct from four scalars representing x, y, z, w
	F_INLINE constexpr FVector4(T a, T b, T c, T d) : LStorageClass(a, b, c, d) {}
	// Construct a copy of another vector
	F_INLINE constexpr FVector4(const FVector4<T>& a) : LStorageClass(a.x, a.y, a.z, a.w) { }
	// Construct from a scalar representing all componenets
	F_INLINE explicit constexpr FVector4(T a) : LStorageClass(a, a, a, a) {}
	// Construct from a pointer to four scalars
	F_INLINE explicit constexpr FVector4(T* p) : LStorageClass(p[0], p[1], p[2], p[3]) {}
	// Constrcut from a 3-dimensional vector representing x, y, z and a scalar representing w
	F_INLINE explicit constexpr FVector4(const FVector3<T>& xyz, T w = 1) : LStorageClass(xyz.x, xyz.y, xyz.z, w) {}
	// Typecast a vector of another type
	template <typename T2> F_INLINE explicit constexpr FVector4(const FVector4<T2>& a) : LStorageClass((T)a.x, (T)a.y, (T)a.z, (T)a.w) { }
	// Construct from a SIMD vector
	template <typename U = T, typename = std::enable_if_t<FVector4Internal::bSupportsSIMD<U>>> F_INLINE explicit FVector4(v128 a) { this->v = a; }

	// operator -
	F_INLINE FVector4<T> operator - () const { return FVector4(-x, -y, -z, -w); }
	// operator +
	F_INLINE FVector4<T> operator + (const FVector4<T>& a) const { return FVector4(x + a.x, y + a.y, z + a.z, w + a.w); }
	// operator -
	F_INLINE FVector4<T> operator - (const FVector4<T>& a) const { return FVector4(x - a.x, y - a.y, z - a.z, w - a.w); }
	// operator *
	F_INLINE FVector4<T> operator * (const FVector4<T>& a) const { return FVector4(x * a.x, y * a.y, z * a.z, w * a.w); }
	// operator /
	F_INLINE FVector4<T> operator / (const FVector4<T>& a) const { return FVector4(x / a.x, y / a.y, z / a.z, w / a.w); }
	// operator +=
	F_INLINE void operator += (const FVector4<T>& a) { x += a.x; y += a.y; z += a.z; w += a.w; }
	// operator -=
	F_INLINE void operator -= (const FVector4<T>& a) { x -= a.x; y -= a.y; z -= a.z; w -= a.w; }
	// operator *=
	F_INLINE void operator *= (const FVector4<T>& a) { x *= a.x; y *= a.y; z *= a.z; w *= a.w; }
	// operator *=
	F_INLINE void operator *= (T a) { x *= a; y *= a; z *= a; w *= a; }
	// operator /=
	F_INLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; w *= Rcp; }
	// operator ==
	F_INLINE bool operator == (const FVector4<T>& a) const { return (x == a.x && y == a.y && z == a.z && w == a.w); }
	// operator !=
	F_INLINE bool operator != (const FVector4<T>& a) const { return (x != a.x || y != a.y || z != a.z || w != a.w); }
	// operator =
	F_INLINE const FVector4<T>& operator = (const FVector4<T>& a) { x = a.x; y = a.y; z = a.z; w = a.w; return *this; }
	// operator []
	F_INLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
	// operator []
	F_INLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 4); return *(&x + i);  }
	// operator *
	F_INLINE friend FVector4<T> operator * (const FVector4<T>& a, const T& b) { return FVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
	// operator *
	F_INLINE friend FVector4<T> operator * (const T& b, const FVector4<T>& a) { return FVector4(a.x * b, a.y * b, a.z * b, a.w * b); }
	// operator /
	F_INLINE friend FVector4<T> operator / (const FVector4<T>& a, const T& b) { return FVector4(a.x / b, a.y / b, a.z / b, a.w / b); }

	// Set the xyz components
	F_INLINE void SetXYZ(const FVector3<T>& xyz) { x = xyz.x; y = xyz.y; z = xyz.z; }
	// Returns the xyz components
	F_INLINE FVector3<T> GetXYZ() const { return FVector3<T>(x, y, z); }
	// Returns true if all components are zero
	F_INLINE bool IsZero() const { return x == T(0) && y == T(0) && z == T(0) && w == T(0); }

	// Normalize xyz and return the previous length
	void Normalize3();
	// Divide by w
	void NormalizeW();

	// Returns the dot product
	static T Dot4(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the dot product of the x,y,z components only
	static T Dot3(const FVector4<T>& a, const FVector3<T>& b);
	// Returns the dot product of the x,y,z components only
	static T Dot3(const FVector4<T>& a, const FVector4<T>& b);
	// Clamp all components to the specified min and max values
	static FVector4<T> Clamp(FVector4<T>& rValue, const FVector4<T>& Min, const FVector4<T>& Max);
	// Returns the normalized xyz input vector
	static FVector4<T> Normalize3(const FVector4<T>& v);
	// Returns the input vector divided by w
	static FVector4<T> NormalizeW(const FVector4<T>& v);
};

// ----------------------------------------------------------------
// Function:	Normalize3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FVector4<T>::Normalize3()
{
	const T Length = (T)FMath::Sqrt(x * x + y * y + z * z);
	F_ASSERT(Length > 0);

	const T LengthRcp = FMath::Rcp(Length);
	x *= LengthRcp;
	y *= LengthRcp;
	z *= LengthRcp;
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE void FVector4<T>::NormalizeW()
{
	F_ASSERT(w != 0);

	const T WRcp = FMath::Rcp(w);
	x *= WRcp;
	y *= WRcp;
	z *= WRcp;
	w = T(1);
}

// ----------------------------------------------------------------
// Function:	Dot4
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Dot4(const FVector4<T>& a, const FVector4<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Dot3(const FVector4<T>& a, const FVector3<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Dot3(const FVector4<T>& a, const FVector4<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Clamp(FVector4<T>& rValue, const FVector4<T>& Min, const FVector4<T>& Max)
{
	return FVector4<T>(FClamp(rValue.x, Min.x, Max.x), FClamp(rValue.y, Min.y, Max.y), FClamp(rValue.z, Min.z, Max.z), FClamp(rValue.w, Min.w, Max.w));
}

// ----------------------------------------------------------------
// Function:	Normalize3
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Normalize3(const FVector4<T>& v)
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
F_INLINE FVector4<T> FVector4<T>::NormalizeW(const FVector4<T>& v)
{
	FVector4<T> Copy(v);
	Copy.NormalizeW();
	return Copy;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SIMD Specialization for float32

// ----------------------------------------------------------------
// Function:	operator +
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator + (const FVector4<float32>& a) const
{
	FVector4<float32> Result;
	Result.v = v128::Add(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator -
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator - (const FVector4<float32>& a) const
{
	FVector4<float32> Result;
	Result.v = v128::Sub(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator * (const FVector4<float32>& a) const
{
	FVector4<float32> Result;
	Result.v = v128::Mul(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator /
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator / (const FVector4<float32>& a) const
{
	FVector4<float32> Result;
	Result.v = v128::Div(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator += (const FVector4<float32>& a)
{
	v = v128::Add(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator -= (const FVector4<float32>& a)
{
	v = v128::Sub(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator *= (const FVector4<float32>& a)
{
	v = v128::Mul(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator *= (float32 a)
{
	v = v128::Mul(v, v128::Scalar(a));
}

// ----------------------------------------------------------------
// Function:	operator /=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator /= (float32 a)
{
	v = v128::Div(v, v128::Scalar(a));
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE const FVector4<float32>& FVector4<float32>::operator = (const FVector4<float32>& a)
{
	v = a.v;
	return *this;
}

// ----------------------------------------------------------------
// Function:	Normalize3
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::Normalize3()
{
	v = v128util::Normalize3(v);
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::NormalizeW()
{
	v = v128util::NormalizeW(v);
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Clamp(FVector4<float32>& rValue, const FVector4<float32>& Min, const FVector4<float32>& Max)
{
	FVector4<float32> Result;
	Result.v = v128::Max(v128::Min(rValue.v, Max.v), Min.v);
	return Result;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SIMD Specialization for int32

// ----------------------------------------------------------------
// Function:	operator +
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator + (const FVector4<int32>& a) const
{
	FVector4<int32> Result;
	Result.v = v128::Add_i32(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator -
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator - (const FVector4<int32>& a) const
{
	FVector4<int32> Result;
	Result.v = v128::Sub_i32(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator * (const FVector4<int32>& a) const
{
	FVector4<int32> Result;
	Result.v = v128::Mul_i32(v, a.v);
	return Result;
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator += (const FVector4<int32>& a)
{
	v = v128::Add_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator -= (const FVector4<int32>& a)
{
	v = v128::Sub_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator *= (const FVector4<int32>& a)
{
	v = v128::Mul_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator *= (int32 a)
{
	v = v128::Mul_i32(v, v128::Load_i32(a, a, a, a));
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description: N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::Clamp(FVector4<int32>& rValue, const FVector4<int32>& Min, const FVector4<int32>& Max)
{
	FVector4<int32> Result;
	Result.v = v128::Max_i32(v128::Min_i32(rValue.v, Max.v), Min.v);
	return Result;
}

// Type definitions for common vector types using GLSL style names
using vec4 = FVector4<float32>;
using ivec4 = FVector4<int32>;
