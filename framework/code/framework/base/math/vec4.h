// ----------------------------------------------------------------
// File: vec4.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <bit>
#include <type_traits>
#include <framework/base/cpu/numericlimits.h>
#include <framework/base/cpu/v128.h>
#include "vec3.h"

#ifdef F_WITH_MATH_SIMD
#	include <framework/base/cpu/v128util.h>
#endif

// ----------------------------------------------------------------
// Namespace:	FVector4Internal
// Description:	N/A
// ----------------------------------------------------------------
namespace FVector4Internal
{
	// Check if type supports SIMD operations
	template <typename T> constexpr bool bSupportsSIMDType = std::is_same_v<T, float32> || std::is_same_v<T, int32>;
#ifdef F_WITH_MATH_SIMD
	template <typename T> constexpr bool bSupportsSIMD = bSupportsSIMDType<T>;
#else
	template <typename T> constexpr bool bSupportsSIMD = false;
#endif

	// ----------------------------------------------------------------
	// Class:		LStorage
	// Description:	Basic storage
	// ----------------------------------------------------------------
	template <typename T, bool bSupportsSIMD>
	struct LStorage
	{
		F_INLINE constexpr LStorage() : x(0), y(0), z(0), w(0) {}
		constexpr LStorage(const LStorage&) = default;
		F_INLINE constexpr LStorage(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}
		constexpr LStorage& operator = (const LStorage&) = default;

		T x, y, z, w;
	};

#ifdef F_WITH_MATH_SIMD
	// ----------------------------------------------------------------
	// Class:		LStorage
	// Description:	Storage with SIMD support
	// ----------------------------------------------------------------
	template <typename T>
	struct LStorage<T, true>
	{
		F_INLINE constexpr LStorage() : v(v128::Zero()) {}
		constexpr LStorage(const LStorage&) = default;
		F_INLINE constexpr LStorage(v128 v2) : v(v2) {}
		F_INLINE constexpr LStorage(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}
		constexpr LStorage& operator = (const LStorage&) = default;

		union
		{
			struct
			{
				T x, y, z, w;
			};
			v128 v;
		};
	};
#endif
}

// ----------------------------------------------------------------
// Class:		FVector4
// Description:	4-dimensional cartesian vector
// ----------------------------------------------------------------
template <typename T>
class alignas(16) FVector4 : public FVector4Internal::LStorage<T, FVector4Internal::bSupportsSIMD<T>>
{
	using LStorageClass = FVector4Internal::LStorage<T, FVector4Internal::bSupportsSIMD<T>>;

public:
	using LStorageClass::x;
	using LStorageClass::y;
	using LStorageClass::z;
	using LStorageClass::w;

	// Construct a zero vector
	F_INLINE constexpr FVector4() : LStorageClass(0, 0, 0, 0) {}
	// Construct from three scalars (w set to 1)
	F_INLINE constexpr FVector4(T a, T b, T c) : LStorageClass(a, b, c, T(1)) {}
	// Construct from four scalars representing x, y, z, w
	F_INLINE constexpr FVector4(T a, T b, T c, T d) : LStorageClass(a, b, c, d) {}
	// Construct a copy of another vector
	constexpr FVector4(const FVector4<T>&) = default;
	// Construct from a scalar representing all components
	F_INLINE explicit constexpr FVector4(T a) : LStorageClass(a, a, a, a) {}
	// Construct from a pointer to four scalars
	F_INLINE explicit constexpr FVector4(T* p) : LStorageClass(p[0], p[1], p[2], p[3]) {}
	// Construct from 3D vector and w scalar
	F_INLINE explicit constexpr FVector4(const FVector3<T>& xyz, T w = 1) : LStorageClass(xyz.x, xyz.y, xyz.z, w) {}
	// Typecast from another vector type
	template <typename T2, typename = std::enable_if_t<!std::is_same_v<T, T2>>>
	F_INLINE explicit constexpr FVector4(const FVector4<T2>& a) : LStorageClass(T(a.x), T(a.y), T(a.z), T(a.w)) {}
	// Construct from a SIMD vector
#ifdef F_WITH_MATH_SIMD
	F_INLINE FVector4(v128 v) requires (FVector4Internal::bSupportsSIMD<T>) { this->v = v; }
#else
	F_INLINE FVector4(v128 v) requires (FVector4Internal::bSupportsSIMDType<T>) : LStorageClass(std::bit_cast<LStorageClass>(v)) {}
#endif

	// Negate vector
	F_INLINE FVector4<T> operator - () const { return FVector4(-x, -y, -z, -w); }
	// Add vectors
	F_INLINE FVector4<T> operator + (const FVector4<T>& a) const { return FVector4(x + a.x, y + a.y, z + a.z, w + a.w); }
	// Subtract vectors
	F_INLINE FVector4<T> operator - (const FVector4<T>& a) const { return FVector4(x - a.x, y - a.y, z - a.z, w - a.w); }
	// Multiply vectors component-wise
	F_INLINE FVector4<T> operator * (const FVector4<T>& a) const { return FVector4(x * a.x, y * a.y, z * a.z, w * a.w); }
	// Divide vectors component-wise
	F_INLINE FVector4<T> operator / (const FVector4<T>& a) const { return FVector4(x / a.x, y / a.y, z / a.z, w / a.w); }
	// Add and assign
	F_INLINE void operator += (const FVector4<T>& a) { x += a.x; y += a.y; z += a.z; w += a.w; }
	// Subtract and assign
	F_INLINE void operator -= (const FVector4<T>& a) { x -= a.x; y -= a.y; z -= a.z; w -= a.w; }
	// Multiply and assign component-wise
	F_INLINE void operator *= (const FVector4<T>& a) { x *= a.x; y *= a.y; z *= a.z; w *= a.w; }
	// Multiply and assign by scalar
	F_INLINE void operator *= (T a) { x *= a; y *= a; z *= a; w *= a; }
	// Divide and assign by scalar
	F_INLINE void operator /= (T a) { T Rcp = 1/a; x *= Rcp; y *= Rcp; z *= Rcp; w *= Rcp; }
	// Compare equality
	F_INLINE bool operator == (const FVector4<T>& a) const { return (x == a.x && y == a.y && z == a.z && w == a.w); }
	// Compare inequality
	F_INLINE bool operator != (const FVector4<T>& a) const { return (x != a.x || y != a.y || z != a.z || w != a.w); }
	// Assign vector
	constexpr FVector4<T>& operator = (const FVector4<T>&) = default;
	// Access component by index
	F_INLINE T& operator [] (int i) { F_ASSERT(i >= 0 && i < 4); return *(&x + i); }
	// Access component by index (const)
	F_INLINE const T& operator [] (int i) const { F_ASSERT(i >= 0 && i < 4); return *(&x + i); }

	// Constructs a FVector4 representing a point (w = 1)
	static constexpr FVector4<T> ConstructPoint(const FVector3<T>& v) { return FVector4<T>(v.x, v.y, v.z, T(1)); }
	// Constructs a FVector4 representing a direction (w = 0)
	static constexpr FVector4<T> ConstructDirection(const FVector3<T>& v) { return FVector4<T>(v.x, v.y, v.z, T(0)); }

	// Returns the dot product of xyz components with FVector3
	static T Dot3(const FVector4<T>& a, const FVector3<T>& b);
	// Returns the dot product of xyz components only
	static T Dot3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the dot product of all four components
	static T Dot4(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the length of xyz components only
	static T Length3(const FVector4<T>& v);
	// Returns the squared length of xyz components only
	static T LengthSqr3(const FVector4<T>& v);
	// Returns the distance between two points (xyz only)
	static T Distance3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the squared distance between two points (xyz only)
	static T DistanceSqr3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the cross product of xyz components only
	static FVector4<T> Cross3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the normalized xyz vector
	static FVector4<T> Normalize3(const FVector4<T>& v);
	// Returns the normalized xyz vector and outputs the original length
	static FVector4<T> Normalize3(const FVector4<T>& v, T& rOutLength);
	// Returns the normalized xyz vector (safe for zero-length)
	static FVector4<T> NormalizeSafe3(const FVector4<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns the normalized xyz vector orthogonal to reference
	static FVector4<T> OrthoNormalize3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the xyz vector reflected around the given normal
	static FVector4<T> Reflect3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the projection of xyz vector onto another
	static FVector4<T> Project3(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the reciprocal of all components
	static FVector4<T> Rcp(const FVector4<T>& v);
	// Returns the reciprocal of xyz components only (w preserved)
	static FVector4<T> Rcp3(const FVector4<T>& v);
	// Returns the vector divided by w
	static FVector4<T> NormalizeW(const FVector4<T>& v);
	// Returns the vector with w replaced by the given value
	static FVector4<T> ReplaceW(const FVector4<T>& v, T w);
	// Returns the component-wise minimum of two vectors
	static FVector4<T> Min(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the component-wise maximum of two vectors
	static FVector4<T> Max(const FVector4<T>& a, const FVector4<T>& b);
	// Returns the component-wise clamped vector
	static FVector4<T> Clamp(const FVector4<T>& Value, const FVector4<T>& Min, const FVector4<T>& Max);
	// Returns the xyz components as FVector3
	static FVector3<T> ToVector3(const FVector4<T>& v);
	// Returns the components as a SIMD vector
	static v128 ToV128(const FVector4<T>& v) requires (FVector4Internal::bSupportsSIMDType<T>);
	// Returns true if all components are almost equal
	static bool IsAlmostEqual(const FVector4<T>& a, const FVector4<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if xyz components are almost equal
	static bool IsAlmostEqual3(const FVector4<T>& a, const FVector4<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if all components are zero
	static bool IsZero(const FVector4<T>& v);
	// Returns true if xyz components are zero
	static bool IsZero3(const FVector4<T>& v);
	// Returns true if xyz components are normalized
	static bool IsNormalized3(const FVector4<T>& v, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
	// Returns true if xyz components of two vectors are orthogonal
	static bool IsOrthogonal3(const FVector4<T>& a, const FVector4<T>& b, T Epsilon = FNumericLimits<T>::GetEpsilonNormal());
};

// ----------------------------------------------------------------
// Function:	operator *
// Description:	Multiply vector by scalar
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> operator * (const FVector4<T>& a, const T& b)
{
	return FVector4<T>(a.x * b, a.y * b, a.z * b, a.w * b);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	Multiply scalar by vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> operator * (const T& b, const FVector4<T>& a)
{
	return FVector4<T>(a.x * b, a.y * b, a.z * b, a.w * b);
}

// ----------------------------------------------------------------
// Function:	operator /
// Description:	Divide vector by scalar
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> operator / (const FVector4<T>& a, const T& b)
{
	return FVector4<T>(a.x / b, a.y / b, a.z / b, a.w / b);
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description:	Computes dot product of xyz with FVector3
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Dot3(const FVector4<T>& a, const FVector3<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description:	Computes dot product of xyz components
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Dot3(const FVector4<T>& a, const FVector4<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

// ----------------------------------------------------------------
// Function:	Dot4
// Description:	Computes dot product of all four components
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Dot4(const FVector4<T>& a, const FVector4<T>& b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
}

// ----------------------------------------------------------------
// Function:	Length3
// Description:	Returns the length of xyz components only
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Length3(const FVector4<T>& v)
{
	return FMath::Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

// ----------------------------------------------------------------
// Function:	LengthSqr3
// Description:	Returns the squared length of xyz components only
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::LengthSqr3(const FVector4<T>& v)
{
	return v.x * v.x + v.y * v.y + v.z * v.z;
}

// ----------------------------------------------------------------
// Function:	Distance3
// Description:	Returns the distance between two points (xyz only)
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::Distance3(const FVector4<T>& a, const FVector4<T>& b)
{
	return Length3(a - b);
}

// ----------------------------------------------------------------
// Function:	DistanceSqr3
// Description:	Returns the squared distance between two points (xyz only)
// ----------------------------------------------------------------
template <typename T>
F_INLINE T FVector4<T>::DistanceSqr3(const FVector4<T>& a, const FVector4<T>& b)
{
	return LengthSqr3(a - b);
}

// ----------------------------------------------------------------
// Function:	Cross3
// Description:	Computes cross product of xyz components
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Cross3(const FVector4<T>& a, const FVector4<T>& b)
{
	return FVector4<T>(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// ----------------------------------------------------------------
// Function:	Normalize3
// Description:	Returns vector with normalized xyz
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Normalize3(const FVector4<T>& v)
{
	const T LengthSqr = v.x * v.x + v.y * v.y + v.z * v.z;
	F_ASSERT(LengthSqr > 0);

	const T LengthRcp = FMath::SqrtRcp(LengthSqr);
	return FVector4<T>(
		v.x * LengthRcp,
		v.y * LengthRcp,
		v.z * LengthRcp,
		v.w
	);
}

// ----------------------------------------------------------------
// Function:	Normalize3
// Description:	Returns vector with normalized xyz and outputs original length
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Normalize3(const FVector4<T>& v, T& rOutLength)
{
	rOutLength = FMath::Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	F_ASSERT(rOutLength > 0);

	const T LengthRcp = FMath::Rcp(rOutLength);
	return FVector4<T>(
		v.x * LengthRcp,
		v.y * LengthRcp,
		v.z * LengthRcp,
		v.w
	);
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe3
// Description:	Returns vector with normalized xyz (safe for zero-length)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::NormalizeSafe3(const FVector4<T>& v, T Epsilon)
{
	const T LengthSqr = v.x * v.x + v.y * v.y + v.z * v.z;
	if (LengthSqr > Epsilon)
	{
		const T LengthRcp = FMath::SqrtRcp(LengthSqr);
		return FVector4<T>(
			v.x * LengthRcp,
			v.y * LengthRcp,
			v.z * LengthRcp,
			v.w
		);
	}

	return v;
}

// ----------------------------------------------------------------
// Function:	OrthoNormalize3
// Description:	Returns orthonormalized xyz vector using Gram-Schmidt
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::OrthoNormalize3(const FVector4<T>& a, const FVector4<T>& b)
{
	return NormalizeSafe3(a - b * Dot3(a, b));
}

// ----------------------------------------------------------------
// Function:	Reflect3
// Description:	Reflects xyz vector around normal
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Reflect3(const FVector4<T>& a, const FVector4<T>& b)
{
	F_ASSERT_MSG(IsNormalized3(b), "Not normalized");
	return a - T(2) * Dot3(a, b) * b;
}

// ----------------------------------------------------------------
// Function:	Project3
// Description:	Projects xyz vector onto another vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Project3(const FVector4<T>& a, const FVector4<T>& b)
{
	F_ASSERT_MSG(IsNormalized3(b), "Not normalized");
	return b * Dot3(a, b);
}

// ----------------------------------------------------------------
// Function:	Rcp
// Description:	Returns the reciprocal of all components
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Rcp(const FVector4<T>& v)
{
	return FVector4<T>(FMath::Rcp(v.x), FMath::Rcp(v.y), FMath::Rcp(v.z), FMath::Rcp(v.w));
}

// ----------------------------------------------------------------
// Function:	Rcp3
// Description:	Returns the reciprocal of xyz components only (w preserved)
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Rcp3(const FVector4<T>& v)
{
	return FVector4<T>(FMath::Rcp(v.x), FMath::Rcp(v.y), FMath::Rcp(v.z), v.w);
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description:	Returns vector divided by w
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::NormalizeW(const FVector4<T>& v)
{
	F_ASSERT(v.w != 0);

	const T wRcp = FMath::Rcp(v.w);
	return FVector4<T>(
		v.x * wRcp,
		v.y * wRcp,
		v.z * wRcp,
		T(1)
	);
}

// ----------------------------------------------------------------
// Function:	ReplaceW
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::ReplaceW(const FVector4<T>& v, T w)
{
	return FVector4<T>(v.x, v.y, v.z, w);
}

// ----------------------------------------------------------------
// Function:	Min
// Description:	Returns component-wise minimum
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Min(const FVector4<T>& a, const FVector4<T>& b)
{
	return FVector4<T>(FMin(a.x, b.x), FMin(a.y, b.y), FMin(a.z, b.z), FMin(a.w, b.w));
}

// ----------------------------------------------------------------
// Function:	Max
// Description:	Returns component-wise maximum
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Max(const FVector4<T>& a, const FVector4<T>& b)
{
	return FVector4<T>(FMax(a.x, b.x), FMax(a.y, b.y), FMax(a.z, b.z), FMax(a.w, b.w));
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description:	Clamps vector components to specified range
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector4<T> FVector4<T>::Clamp(const FVector4<T>& Value, const FVector4<T>& Min, const FVector4<T>& Max)
{
	return FVector4<T>(FClamp(Value.x, Min.x, Max.x), FClamp(Value.y, Min.y, Max.y), FClamp(Value.z, Min.z, Max.z), FClamp(Value.w, Min.w, Max.w));
}

// ----------------------------------------------------------------
// Function:	ToVector3
// Description:	Returns the xyz components as FVector3
// ----------------------------------------------------------------
template <typename T>
F_INLINE FVector3<T> FVector4<T>::ToVector3(const FVector4<T>& v)
{
	return FVector3<T>(v.x, v.y, v.z);
}

// ----------------------------------------------------------------
// Function:	ToV128
// Description:	Returns the components as a SIMD vector
// ----------------------------------------------------------------
template <typename T>
F_INLINE v128 FVector4<T>::ToV128(const FVector4<T>& v) requires (FVector4Internal::bSupportsSIMDType<T>)
{
#ifdef F_WITH_MATH_SIMD
	return v.v;
#else
	return std::bit_cast<v128>(static_cast<const LStorageClass&>(v));
#endif
}

// ----------------------------------------------------------------
// Function:	IsAlmostEqual
// Description:	Returns true if all components are almost equal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector4<T>::IsAlmostEqual(const FVector4<T>& a, const FVector4<T>& b, T Epsilon)
{
	return FMath::IsAlmostEqual(a.x, b.x, Epsilon) && FMath::IsAlmostEqual(a.y, b.y, Epsilon) && FMath::IsAlmostEqual(a.z, b.z, Epsilon) && FMath::IsAlmostEqual(a.w, b.w, Epsilon);
}

// ----------------------------------------------------------------
// Function:	IsAlmostEqual3
// Description:	Returns true if xyz components are almost equal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector4<T>::IsAlmostEqual3(const FVector4<T>& a, const FVector4<T>& b, T Epsilon)
{
	return FMath::IsAlmostEqual(a.x, b.x, Epsilon) && FMath::IsAlmostEqual(a.y, b.y, Epsilon) && FMath::IsAlmostEqual(a.z, b.z, Epsilon);
}

// ----------------------------------------------------------------
// Function:	IsZero
// Description:	Returns true if all components are zero
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector4<T>::IsZero(const FVector4<T>& v)
{
	return v.x == T(0) && v.y == T(0) && v.z == T(0) && v.w == T(0);
}

// ----------------------------------------------------------------
// Function:	IsZero3
// Description:	Returns true if xyz components are zero
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector4<T>::IsZero3(const FVector4<T>& v)
{
	return v.x == T(0) && v.y == T(0) && v.z == T(0);
}

// ----------------------------------------------------------------
// Function:	IsNormalized3
// Description:	Returns true if xyz components are normalized
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector4<T>::IsNormalized3(const FVector4<T>& v, T Epsilon)
{
	return FMath::Abs(LengthSqr3(v) - T(1)) < Epsilon;
}

// ----------------------------------------------------------------
// Function:	IsOrthogonal3
// Description:	Returns true if xyz components of two vectors are orthogonal
// ----------------------------------------------------------------
template <typename T>
F_INLINE bool FVector4<T>::IsOrthogonal3(const FVector4<T>& a, const FVector4<T>& b, T Epsilon)
{
	return FMath::Abs(Dot3(a, b)) < Epsilon;
}

#ifdef F_WITH_MATH_SIMD

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SIMD Specialization for float32

// ----------------------------------------------------------------
// Function:	operator -
// Description:	SIMD-optimized negation
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator - () const
{
	return v128::Negate(v);
}

// ----------------------------------------------------------------
// Function:	operator +
// Description:	SIMD-optimized addition
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator + (const FVector4<float32>& a) const
{
	return v128::Add(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator -
// Description:	SIMD-optimized subtraction
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator - (const FVector4<float32>& a) const
{
	return v128::Sub(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized multiplication
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator * (const FVector4<float32>& a) const
{
	return v128::Mul(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator /
// Description:	SIMD-optimized division
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::operator / (const FVector4<float32>& a) const
{
	return v128::Div(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized vector * scalar
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> operator * (const FVector4<float32>& a, const float32& b)
{
	return v128::Mul(a.v, v128::Scalar(b));
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized scalar * vector
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> operator * (const float32& b, const FVector4<float32>& a)
{
	return v128::Mul(a.v, v128::Scalar(b));
}

// ----------------------------------------------------------------
// Function:	operator /
// Description:	SIMD-optimized vector / scalar
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> operator / (const FVector4<float32>& a, const float32& b)
{
	return v128::Div(a.v, v128::Scalar(b));
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description:	SIMD-optimized add and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator += (const FVector4<float32>& a)
{
	v = v128::Add(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description:	SIMD-optimized subtract and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator -= (const FVector4<float32>& a)
{
	v = v128::Sub(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description:	SIMD-optimized multiply and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator *= (const FVector4<float32>& a)
{
	v = v128::Mul(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description:	SIMD-optimized scalar multiply and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator *= (float32 a)
{
	v = v128::Mul(v, v128::Scalar(a));
}

// ----------------------------------------------------------------
// Function:	operator /=
// Description:	SIMD-optimized scalar divide and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<float32>::operator /= (float32 a)
{
	v = v128::Div(v, v128::Scalar(a));
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	SIMD-optimized equality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::operator == (const FVector4<float32>& a) const
{
	return v128::All(v128::CompareEQ(v, a.v));
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description:	SIMD-optimized inequality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::operator != (const FVector4<float32>& a) const
{
	return v128::Any(v128::CompareNEQ(v, a.v));
}

// ----------------------------------------------------------------
// Function:	Dot3
// Description:	SIMD-optimized xyz dot product
// ----------------------------------------------------------------
template <>
F_INLINE float32 FVector4<float32>::Dot3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	return v128::Extract<0>(v128::Dot3(a.v, b.v));
}

// ----------------------------------------------------------------
// Function:	Dot4
// Description:	SIMD-optimized 4D dot product
// ----------------------------------------------------------------
template <>
F_INLINE float32 FVector4<float32>::Dot4(const FVector4<float32>& a, const FVector4<float32>& b)
{
	return v128::Extract<0>(v128::Dot4(a.v, b.v));
}

// ----------------------------------------------------------------
// Function:	Length3
// Description:	SIMD-optimized xyz length calculation
// ----------------------------------------------------------------
template <>
F_INLINE float32 FVector4<float32>::Length3(const FVector4<float32>& v)
{
	return FMath::Sqrt(v128::Extract<0>(v128::Dot3(v.v, v.v)));
}

// ----------------------------------------------------------------
// Function:	LengthSqr3
// Description:	SIMD-optimized xyz squared length
// ----------------------------------------------------------------
template <>
F_INLINE float32 FVector4<float32>::LengthSqr3(const FVector4<float32>& v)
{
	return v128::Extract<0>(v128::Dot3(v.v, v.v));
}

// ----------------------------------------------------------------
// Function:	Distance3
// Description:	SIMD-optimized distance calculation
// ----------------------------------------------------------------
template <>
F_INLINE float32 FVector4<float32>::Distance3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	const v128 Diff = v128::Sub(a.v, b.v);
	return v128::Extract<0>(v128::Sqrt(v128::Dot3(Diff, Diff)));
}

// ----------------------------------------------------------------
// Function:	DistanceSqr3
// Description:	SIMD-optimized squared distance
// ----------------------------------------------------------------
template <>
F_INLINE float32 FVector4<float32>::DistanceSqr3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	const v128 Diff = v128::Sub(a.v, b.v);
	return v128::Extract<0>(v128::Dot3(Diff, Diff));
}

// ----------------------------------------------------------------
// Function:	Cross3
// Description:	SIMD-optimized xyz cross product
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Cross3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	return FVector4<float32>(v128Util::Cross3(a.v, b.v));
}

// ----------------------------------------------------------------
// Function:	Normalize3
// Description:	SIMD-optimized xyz normalization
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Normalize3(const FVector4<float32>& v)
{
	return v128Util::Normalize3(v.v);
}

// ----------------------------------------------------------------
// Function:	NormalizeW
// Description:	SIMD-optimized perspective divide
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::NormalizeW(const FVector4<float32>& v)
{
	return v128Util::NormalizeW(v.v);
}

// ----------------------------------------------------------------
// Function:	ReplaceW
// Description:	N/A
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::ReplaceW(const FVector4<float32>& v, float32 w)
{
	return v128::ReplaceW(v.v, v128::Scalar(w));
}

// ----------------------------------------------------------------
// Function:	NormalizeSafe3
// Description:	SIMD-optimized xyz normalization (safe for zero-length, branchless)
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::NormalizeSafe3(const FVector4<float32>& v, float32 Epsilon)
{
	const v128 Vector = v.v;
	const v128 LengthSqr = v128::Dot3(Vector, Vector);
	const v128 Normalized = v128Util::Normalize3(Vector);
	const v128 Mask = v128::CompareG(LengthSqr, v128::Scalar(Epsilon));
	return v128::Select(Vector, Normalized, Mask);
}

// ----------------------------------------------------------------
// Function:	OrthoNormalize3
// Description:	SIMD-optimized orthonormalization using Gram-Schmidt
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::OrthoNormalize3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	const v128 VectorA = a.v;
	const v128 VectorB = b.v;
	const v128 Dot = v128::Dot3(VectorA, VectorB);
	const v128 Projection = v128::Mul(VectorB, Dot);
	const v128 Orthogonal = v128::Sub(VectorA, Projection);
	return NormalizeSafe3(Orthogonal);
}

// ----------------------------------------------------------------
// Function:	Reflect3
// Description:	SIMD-optimized xyz reflection around normal
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Reflect3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	const v128 Dot = v128::Dot3(a.v, b.v);
	return v128::Sub(a.v, v128::Mul(v128::Add(Dot, Dot), b.v));
}

// ----------------------------------------------------------------
// Function:	Project3
// Description:	SIMD-optimized xyz projection onto another vector
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Project3(const FVector4<float32>& a, const FVector4<float32>& b)
{
	return v128::Mul(b.v, v128::Dot3(a.v, b.v));
}

// ----------------------------------------------------------------
// Function:	Rcp
// Description:	SIMD-optimized reciprocal of all components
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Rcp(const FVector4<float32>& v)
{
	return v128::Rcp(v.v);
}

// ----------------------------------------------------------------
// Function:	Rcp3
// Description:	SIMD-optimized reciprocal of xyz components only
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Rcp3(const FVector4<float32>& v)
{
	return v128::ReplaceW(v128::Rcp(v.v), v.v);
}

// ----------------------------------------------------------------
// Function:	Min
// Description:	SIMD-optimized component-wise minimum
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Min(const FVector4<float32>& a, const FVector4<float32>& b)
{
	return v128::Min(a.v, b.v);
}

// ----------------------------------------------------------------
// Function:	Max
// Description:	SIMD-optimized component-wise maximum
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Max(const FVector4<float32>& a, const FVector4<float32>& b)
{
	return v128::Max(a.v, b.v);
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description:	SIMD-optimized component-wise clamp
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<float32> FVector4<float32>::Clamp(const FVector4<float32>& Value, const FVector4<float32>& Min, const FVector4<float32>& Max)
{
	return v128::Max(v128::Min(Value.v, Max.v), Min.v);
}

// ----------------------------------------------------------------
// Function:	IsAlmostEqual
// Description:	SIMD-optimized almost equal comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::IsAlmostEqual(const FVector4<float32>& a, const FVector4<float32>& b, float32 Epsilon)
{
	const v128 Delta = v128::Abs(v128::Sub(a.v, b.v));
	return v128::All(v128::CompareL(Delta, v128::Scalar(Epsilon)));
}

// ----------------------------------------------------------------
// Function:	IsAlmostEqual3
// Description:	SIMD-optimized xyz almost equal comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::IsAlmostEqual3(const FVector4<float32>& a, const FVector4<float32>& b, float32 Epsilon)
{
	const v128 Delta = v128::Abs(v128::Sub(a.v, b.v));
	const v128 Mask = v128::ReplaceW(v128::CompareL(Delta, v128::Scalar(Epsilon)), v128::Scalar_i32(-1));
	return v128::All(Mask);
}

// ----------------------------------------------------------------
// Function:	IsZero
// Description:	SIMD-optimized zero check
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::IsZero(const FVector4<float32>& v)
{
	return v128::All(v128::CompareEQ(v.v, v128::Zero()));
}

// ----------------------------------------------------------------
// Function:	IsNormalized3
// Description:	SIMD-optimized check if xyz components are normalized
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::IsNormalized3(const FVector4<float32>& v, float32 Epsilon)
{
	const float32 LengthSqr = v128::Extract<0>(v128::Dot3(v.v, v.v));
	return FMath::Abs(LengthSqr - 1.0f) < Epsilon;
}

// ----------------------------------------------------------------
// Function:	IsOrthogonal3
// Description:	SIMD-optimized check if xyz components are orthogonal
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<float32>::IsOrthogonal3(const FVector4<float32>& a, const FVector4<float32>& b, float32 Epsilon)
{
	const float32 Dot = v128::Extract<0>(v128::Dot3(a.v, b.v));
	return FMath::Abs(Dot) < Epsilon;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// SIMD Specialization for int32

// ----------------------------------------------------------------
// Function:	operator -
// Description:	SIMD-optimized negation
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator - () const
{
	return v128::Negate_i32(v);
}

// ----------------------------------------------------------------
// Function:	operator +
// Description:	SIMD-optimized addition
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator + (const FVector4<int32>& a) const
{
	return v128::Add_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator -
// Description:	SIMD-optimized subtraction
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator - (const FVector4<int32>& a) const
{
	return v128::Sub_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized multiplication
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::operator * (const FVector4<int32>& a) const
{
	return v128::Mul_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description:	SIMD-optimized add and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator += (const FVector4<int32>& a)
{
	v = v128::Add_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description:	SIMD-optimized subtract and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator -= (const FVector4<int32>& a)
{
	v = v128::Sub_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description:	SIMD-optimized multiply and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator *= (const FVector4<int32>& a)
{
	v = v128::Mul_i32(v, a.v);
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description:	SIMD-optimized scalar multiply and assign
// ----------------------------------------------------------------
template <>
F_INLINE void FVector4<int32>::operator *= (int32 a)
{
	v = v128::Mul_i32(v, v128::Scalar_i32(a));
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized vector * scalar
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> operator * (const FVector4<int32>& a, const int32& b)
{
	return v128::Mul_i32(a.v, v128::Scalar_i32(b));
}

// ----------------------------------------------------------------
// Function:	operator *
// Description:	SIMD-optimized scalar * vector
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> operator * (const int32& b, const FVector4<int32>& a)
{
	return v128::Mul_i32(a.v, v128::Scalar_i32(b));
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	SIMD-optimized equality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<int32>::operator == (const FVector4<int32>& a) const
{
	return v128::All(v128::CompareEQ_i32(v, a.v));
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description:	SIMD-optimized inequality comparison
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<int32>::operator != (const FVector4<int32>& a) const
{
	return v128::Any(v128::CompareNEQ_i32(v, a.v));
}

// ----------------------------------------------------------------
// Function:	Min
// Description:	SIMD-optimized component-wise minimum
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::Min(const FVector4<int32>& a, const FVector4<int32>& b)
{
	return v128::Min_i32(a.v, b.v);
}

// ----------------------------------------------------------------
// Function:	Max
// Description:	SIMD-optimized component-wise maximum
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::Max(const FVector4<int32>& a, const FVector4<int32>& b)
{
	return v128::Max_i32(a.v, b.v);
}

// ----------------------------------------------------------------
// Function:	Clamp
// Description:	SIMD-optimized component-wise clamp
// ----------------------------------------------------------------
template <>
F_INLINE FVector4<int32> FVector4<int32>::Clamp(const FVector4<int32>& Value, const FVector4<int32>& Min, const FVector4<int32>& Max)
{
	return v128::Max_i32(v128::Min_i32(Value.v, Max.v), Min.v);
}

// ----------------------------------------------------------------
// Function:	IsZero
// Description:	SIMD-optimized zero check
// ----------------------------------------------------------------
template <>
F_INLINE bool FVector4<int32>::IsZero(const FVector4<int32>& v)
{
	return v128::All(v128::CompareEQ_i32(v.v, v128::Zero()));
}

#endif // F_WITH_MATH_SIMD

// Type definitions for common vector types using GLSL style names
using vec4 = FVector4<float32>;
using ivec4 = FVector4<int32>;

// Keep vectors trivially copyable so they work with std::atomic and memcpy
F_ASSERT_STATIC(std::is_trivially_copyable_v<vec4>);
F_ASSERT_STATIC(std::is_trivially_copyable_v<ivec4>);
