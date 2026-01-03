// ----------------------------------------------------------------
// File: unittest_math_vector.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/math.h>
#include "unittester.h"
#include <type_traits>

// ----------------------------------------------------------------
// Function:	TestFVector2_Construction
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector2_Construction()
{
	// Default constructor
	FVector2<T> v0;
	if (v0.x != T(0) || v0.y != T(0))
		return __LINE__;

	// Component constructor
	FVector2<T> v1(T(3), T(4));
	if (v1.x != T(3) || v1.y != T(4))
		return __LINE__;

	// Copy constructor
	FVector2<T> v2(v1);
	if (v2.x != T(3) || v2.y != T(4))
		return __LINE__;

	// Scalar constructor
	FVector2<T> v3(T(5));
	if (v3.x != T(5) || v3.y != T(5))
		return __LINE__;

	// Array constructor
	T arr[] = { T(7), T(8) };
	FVector2<T> v4(arr);
	if (v4.x != T(7) || v4.y != T(8))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector2_Operators
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector2_Operators()
{
	FVector2<T> v1(T(3), T(4));
	FVector2<T> v2(T(1), T(2));

	// Unary minus
	FVector2<T> v3 = -v1;
	if (v3.x != T(-3) || v3.y != T(-4))
		return __LINE__;

	// Addition
	FVector2<T> v4 = v1 + v2;
	if (v4.x != T(4) || v4.y != T(6))
		return __LINE__;

	// Subtraction
	FVector2<T> v5 = v1 - v2;
	if (v5.x != T(2) || v5.y != T(2))
		return __LINE__;

	// Component-wise multiplication
	FVector2<T> v6 = v1 * v2;
	if (v6.x != T(3) || v6.y != T(8))
		return __LINE__;

	// Component-wise division
	FVector2<T> v7 = v1 / v2;
	if (v7.x != T(3) || v7.y != T(2))
		return __LINE__;

	// Scalar multiplication
	FVector2<T> v8 = v1 * T(2);
	if (v8.x != T(6) || v8.y != T(8))
		return __LINE__;

	FVector2<T> v9 = T(2) * v1;
	if (v9.x != T(6) || v9.y != T(8))
		return __LINE__;

	// Scalar division
	FVector2<T> v10 = v1 / T(2);
	if (v10.x != T(3) / T(2) || v10.y != T(4) / T(2))
		return __LINE__;

	// Compound assignment operators
	FVector2<T> v11(T(3), T(4));
	v11 += v2;
	if (v11.x != T(4) || v11.y != T(6))
		return __LINE__;

	v11 -= v2;
	if (v11.x != T(3) || v11.y != T(4))
		return __LINE__;

	v11 *= v2;
	if (v11.x != T(3) || v11.y != T(8))
		return __LINE__;

	v11 = FVector2<T>(T(10), T(20));
	v11 *= T(2);
	if (v11.x != T(20) || v11.y != T(40))
		return __LINE__;

	// Note: /= operator uses reciprocal (1/a) which doesn't work for integer types
	// Only test for floating point types
	if constexpr (std::is_floating_point_v<T>)
	{
		v11 /= T(2);
		if (v11.x != T(10) || v11.y != T(20))
			return __LINE__;
	}

	// Equality operators
	FVector2<T> v12(T(3), T(4));
	FVector2<T> v13(T(3), T(4));
	FVector2<T> v14(T(5), T(6));

	if (!(v12 == v13))
		return __LINE__;
	if (v12 != v13)
		return __LINE__;
	if (v12 == v14)
		return __LINE__;
	if (!(v12 != v14))
		return __LINE__;

	// Array subscript operator
	if (v1[0] != T(3) || v1[1] != T(4))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector2_FloatMethods
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector2_FloatMethods()
{
	FVector2<T> v1(T(3), T(4));

	// Length
	T Length = v1.GetLength();
	if (FMath::Abs(Length - T(5)) > T(0.0001))
		return __LINE__;

	// Length squared
	T LengthSqr = v1.GetLengthSqr();
	if (LengthSqr != T(25))
		return __LINE__;

	// Distance
	FVector2<T> v2(T(0), T(0));
	T Distance = v1.GetDistance(v2);
	if (FMath::Abs(Distance - T(5)) > T(0.0001))
		return __LINE__;

	// Distance squared
	T DistanceSqr = v1.GetDistanceSqr(v2);
	if (DistanceSqr != T(25))
		return __LINE__;

	// IsZero
	if (v1.IsZero())
		return __LINE__;
	if (!v2.IsZero())
		return __LINE__;

	// Normalize
	FVector2<T> v3(T(3), T(4));
	T PrevLength = v3.Normalize();
	if (FMath::Abs(PrevLength - T(5)) > T(0.0001))
		return __LINE__;
	if (!v3.IsNormalized())
		return __LINE__;

	// NormalizeSafe
	FVector2<T> v4(T(0), T(0));
	v4.NormalizeSafe();
	if (!v4.IsZero())
		return __LINE__;

	// Dot product
	FVector2<T> v5(T(1), T(0));
	FVector2<T> v6(T(0), T(1));
	T Dot1 = FVector2<T>::Dot(v5, v6);
	if (Dot1 != T(0))
		return __LINE__;

	T Dot2 = FVector2<T>::Dot(v5, v5);
	if (Dot2 != T(1))
		return __LINE__;

	// IsOrthogonal
	if (!v5.IsOrthogonal(v6))
		return __LINE__;

	// Normalize static
	FVector2<T> v7 = FVector2<T>::Normalize(FVector2<T>(T(3), T(4)));
	if (!v7.IsNormalized())
		return __LINE__;

	// NormalizeSafe static
	FVector2<T> v8 = FVector2<T>::NormalizeSafe(FVector2<T>(T(0), T(0)));
	if (!v8.IsZero())
		return __LINE__;

	// Reflect
	FVector2<T> Input(T(1), T(-1));
	Input.Normalize();
	FVector2<T> Normal(T(0), T(1));
	FVector2<T> Reflected = FVector2<T>::Reflect(Input, Normal);
	FVector2<T> Expected(Input.x, -Input.y);
	if (FMath::Abs(Reflected.x - Expected.x) > T(0.0001) ||
	    FMath::Abs(Reflected.y - Expected.y) > T(0.0001))
		return __LINE__;

	// Project
	FVector2<T> v9(T(3), T(4));
	FVector2<T> v10(T(1), T(0));
	FVector2<T> Projected = FVector2<T>::Project(v9, v10);
	if (FMath::Abs(Projected.x - T(3)) > T(0.0001) ||
	    FMath::Abs(Projected.y - T(0)) > T(0.0001))
		return __LINE__;

	// Clamp
	FVector2<T> v11(T(5), T(15));
	FVector2<T> Min(T(0), T(0));
	FVector2<T> Max(T(10), T(10));
	FVector2<T> Clamped = FVector2<T>::Clamp(v11, Min, Max);
	if (Clamped.x != T(5) || Clamped.y != T(10))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector3_Construction
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector3_Construction()
{
	// Default constructor
	FVector3<T> v0;
	if (v0.x != T(0) || v0.y != T(0) || v0.z != T(0))
		return __LINE__;

	// Component constructor
	FVector3<T> v1(T(3), T(4), T(5));
	if (v1.x != T(3) || v1.y != T(4) || v1.z != T(5))
		return __LINE__;

	// Copy constructor
	FVector3<T> v2(v1);
	if (v2.x != T(3) || v2.y != T(4) || v2.z != T(5))
		return __LINE__;

	// Scalar constructor
	FVector3<T> v3(T(5));
	if (v3.x != T(5) || v3.y != T(5) || v3.z != T(5))
		return __LINE__;

	// Array constructor
	T arr[] = { T(7), T(8), T(9) };
	FVector3<T> v4(arr);
	if (v4.x != T(7) || v4.y != T(8) || v4.z != T(9))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector3_Operators
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector3_Operators()
{
	FVector3<T> v1(T(3), T(4), T(5));
	FVector3<T> v2(T(1), T(2), T(3));

	// Unary minus
	FVector3<T> v3 = -v1;
	if (v3.x != T(-3) || v3.y != T(-4) || v3.z != T(-5))
		return __LINE__;

	// Addition
	FVector3<T> v4 = v1 + v2;
	if (v4.x != T(4) || v4.y != T(6) || v4.z != T(8))
		return __LINE__;

	// Subtraction
	FVector3<T> v5 = v1 - v2;
	if (v5.x != T(2) || v5.y != T(2) || v5.z != T(2))
		return __LINE__;

	// Component-wise multiplication
	FVector3<T> v6 = v1 * v2;
	if (v6.x != T(3) || v6.y != T(8) || v6.z != T(15))
		return __LINE__;

	// Component-wise division
	FVector3<T> v7 = v1 / v2;
	if (v7.x != T(3) || v7.y != T(2) || v7.z != T(5) / T(3))
		return __LINE__;

	// Scalar multiplication
	FVector3<T> v8 = v1 * T(2);
	if (v8.x != T(6) || v8.y != T(8) || v8.z != T(10))
		return __LINE__;

	FVector3<T> v9 = T(2) * v1;
	if (v9.x != T(6) || v9.y != T(8) || v9.z != T(10))
		return __LINE__;

	// Scalar division
	FVector3<T> v10 = v1 / T(2);
	if (v10.x != T(3) / T(2) || v10.y != T(4) / T(2) || v10.z != T(5) / T(2))
		return __LINE__;

	// Compound assignment operators
	FVector3<T> v11(T(3), T(4), T(5));
	v11 += v2;
	if (v11.x != T(4) || v11.y != T(6) || v11.z != T(8))
		return __LINE__;

	v11 -= v2;
	if (v11.x != T(3) || v11.y != T(4) || v11.z != T(5))
		return __LINE__;

	v11 *= v2;
	if (v11.x != T(3) || v11.y != T(8) || v11.z != T(15))
		return __LINE__;

	v11 = FVector3<T>(T(10), T(20), T(30));
	v11 *= T(2);
	if (v11.x != T(20) || v11.y != T(40) || v11.z != T(60))
		return __LINE__;

	// Note: /= operator uses reciprocal (1/a) which doesn't work for integer types
	// Only test for floating point types
	if constexpr (std::is_floating_point_v<T>)
	{
		v11 /= T(2);
		if (v11.x != T(10) || v11.y != T(20) || v11.z != T(30))
			return __LINE__;
	}

	// Equality operators
	FVector3<T> v12(T(3), T(4), T(5));
	FVector3<T> v13(T(3), T(4), T(5));
	FVector3<T> v14(T(5), T(6), T(7));

	if (!(v12 == v13))
		return __LINE__;
	if (v12 != v13)
		return __LINE__;
	if (v12 == v14)
		return __LINE__;
	if (!(v12 != v14))
		return __LINE__;

	// Array subscript operator
	if (v1[0] != T(3) || v1[1] != T(4) || v1[2] != T(5))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector3_FloatMethods
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector3_FloatMethods()
{
	FVector3<T> v1(T(2), T(3), T(6));

	// Length
	T Length = v1.GetLength();
	if (FMath::Abs(Length - T(7)) > T(0.0001))
		return __LINE__;

	// Length squared
	T LengthSqr = v1.GetLengthSqr();
	if (LengthSqr != T(49))
		return __LINE__;

	// Distance
	FVector3<T> v2(T(0), T(0), T(0));
	T Distance = v1.GetDistanceTo(v2);
	if (FMath::Abs(Distance - T(7)) > T(0.0001))
		return __LINE__;

	// Distance squared
	T DistanceSqr = v1.GetDistanceToSqr(v2);
	if (DistanceSqr != T(49))
		return __LINE__;

	// IsZero
	if (v1.IsZero())
		return __LINE__;
	if (!v2.IsZero())
		return __LINE__;

	// Normalize
	FVector3<T> v3(T(2), T(3), T(6));
	T PrevLength = v3.Normalize();
	if (FMath::Abs(PrevLength - T(7)) > T(0.0001))
		return __LINE__;
	if (!v3.IsNormalized())
		return __LINE__;

	// NormalizeSafe
	FVector3<T> v4(T(0), T(0), T(0));
	v4.NormalizeSafe();
	if (!v4.IsZero())
		return __LINE__;

	// Dot product
	FVector3<T> v5(T(1), T(0), T(0));
	FVector3<T> v6(T(0), T(1), T(0));
	T Dot1 = FVector3<T>::Dot(v5, v6);
	if (Dot1 != T(0))
		return __LINE__;

	T Dot2 = FVector3<T>::Dot(v5, v5);
	if (Dot2 != T(1))
		return __LINE__;

	// Cross product
	FVector3<T> v7(T(1), T(0), T(0));
	FVector3<T> v8(T(0), T(1), T(0));
	FVector3<T> Cross = FVector3<T>::Cross(v7, v8);
	if (Cross.x != T(0) || Cross.y != T(0) || Cross.z != T(1))
		return __LINE__;

	// IsOrthogonal
	if (!v5.IsOrthogonal(v6))
		return __LINE__;

	// Normalize static
	FVector3<T> v9 = FVector3<T>::Normalize(FVector3<T>(T(2), T(3), T(6)));
	if (!v9.IsNormalized())
		return __LINE__;

	// NormalizeSafe static
	FVector3<T> v10 = FVector3<T>::NormalizeSafe(FVector3<T>(T(0), T(0), T(0)));
	if (!v10.IsZero())
		return __LINE__;

	// Reflect
	FVector3<T> Input(T(1), T(-1), T(0));
	Input.Normalize();
	FVector3<T> Normal(T(0), T(1), T(0));
	FVector3<T> Reflected = FVector3<T>::Reflect(Input, Normal);
	FVector3<T> Expected(Input.x, -Input.y, Input.z);
	if (FMath::Abs(Reflected.x - Expected.x) > T(0.0001) ||
	    FMath::Abs(Reflected.y - Expected.y) > T(0.0001) ||
	    FMath::Abs(Reflected.z - Expected.z) > T(0.0001))
		return __LINE__;

	// Project
	FVector3<T> v11(T(3), T(4), T(5));
	FVector3<T> v12(T(1), T(0), T(0));
	FVector3<T> Projected = FVector3<T>::Project(v11, v12);
	if (FMath::Abs(Projected.x - T(3)) > T(0.0001) ||
	    FMath::Abs(Projected.y - T(0)) > T(0.0001) ||
	    FMath::Abs(Projected.z - T(0)) > T(0.0001))
		return __LINE__;

	// Clamp
	FVector3<T> v13(T(5), T(15), T(-5));
	FVector3<T> Min(T(0), T(0), T(0));
	FVector3<T> Max(T(10), T(10), T(10));
	FVector3<T> Clamped = FVector3<T>::Clamp(v13, Min, Max);
	if (Clamped.x != T(5) || Clamped.y != T(10) || Clamped.z != T(0))
		return __LINE__;

	// OrthoNormalize
	FVector3<T> v14(T(1), T(0.5), T(0));
	FVector3<T> Reference(T(1), T(0), T(0));
	FVector3<T> Ortho = FVector3<T>::OrthoNormalize(v14, Reference);
	if (FMath::Abs(FVector3<T>::Dot(Ortho, Reference)) > T(0.0001))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector4_Construction
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector4_Construction()
{
	// Default constructor
	FVector4<T> v0;
	if (v0.x != T(0) || v0.y != T(0) || v0.z != T(0) || v0.w != T(0))
		return __LINE__;

	// 3-component constructor (w defaults to 1)
	FVector4<T> v1(T(3), T(4), T(5));
	if (v1.x != T(3) || v1.y != T(4) || v1.z != T(5) || v1.w != T(1))
		return __LINE__;

	// 4-component constructor
	FVector4<T> v2(T(3), T(4), T(5), T(6));
	if (v2.x != T(3) || v2.y != T(4) || v2.z != T(5) || v2.w != T(6))
		return __LINE__;

	// Copy constructor
	FVector4<T> v3(v2);
	if (v3.x != T(3) || v3.y != T(4) || v3.z != T(5) || v3.w != T(6))
		return __LINE__;

	// Scalar constructor
	FVector4<T> v4(T(5));
	if (v4.x != T(5) || v4.y != T(5) || v4.z != T(5) || v4.w != T(5))
		return __LINE__;

	// Array constructor
	T arr[] = { T(7), T(8), T(9), T(10) };
	FVector4<T> v5(arr);
	if (v5.x != T(7) || v5.y != T(8) || v5.z != T(9) || v5.w != T(10))
		return __LINE__;

	// FVector3 constructor
	FVector3<T> v3d(T(1), T(2), T(3));
	FVector4<T> v6(v3d, T(4));
	if (v6.x != T(1) || v6.y != T(2) || v6.z != T(3) || v6.w != T(4))
		return __LINE__;

	FVector4<T> v7(v3d);
	if (v7.x != T(1) || v7.y != T(2) || v7.z != T(3) || v7.w != T(1))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector4_Operators
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector4_Operators()
{
	FVector4<T> v1(T(3), T(4), T(5), T(6));
	FVector4<T> v2(T(1), T(2), T(3), T(4));

	// Unary minus
	FVector4<T> v3 = -v1;
	if (v3.x != T(-3) || v3.y != T(-4) || v3.z != T(-5) || v3.w != T(-6))
		return __LINE__;

	// Addition
	FVector4<T> v4 = v1 + v2;
	if (v4.x != T(4) || v4.y != T(6) || v4.z != T(8) || v4.w != T(10))
		return __LINE__;

	// Subtraction
	FVector4<T> v5 = v1 - v2;
	if (v5.x != T(2) || v5.y != T(2) || v5.z != T(2) || v5.w != T(2))
		return __LINE__;

	// Component-wise multiplication
	FVector4<T> v6 = v1 * v2;
	if (v6.x != T(3) || v6.y != T(8) || v6.z != T(15) || v6.w != T(24))
		return __LINE__;

	// Component-wise division
	FVector4<T> v7 = v1 / v2;
	if (v7.x != T(3) || v7.y != T(2) || v7.z != T(5) / T(3) || v7.w != T(6) / T(4))
		return __LINE__;

	// Scalar multiplication
	FVector4<T> v8 = v1 * T(2);
	if (v8.x != T(6) || v8.y != T(8) || v8.z != T(10) || v8.w != T(12))
		return __LINE__;

	FVector4<T> v9 = T(2) * v1;
	if (v9.x != T(6) || v9.y != T(8) || v9.z != T(10) || v9.w != T(12))
		return __LINE__;

	// Scalar division
	FVector4<T> v10 = v1 / T(2);
	if (v10.x != T(3) / T(2) || v10.y != T(4) / T(2) || v10.z != T(5) / T(2) || v10.w != T(6) / T(2))
		return __LINE__;

	// Compound assignment operators
	FVector4<T> v11(T(3), T(4), T(5), T(6));
	v11 += v2;
	if (v11.x != T(4) || v11.y != T(6) || v11.z != T(8) || v11.w != T(10))
		return __LINE__;

	v11 -= v2;
	if (v11.x != T(3) || v11.y != T(4) || v11.z != T(5) || v11.w != T(6))
		return __LINE__;

	v11 *= v2;
	if (v11.x != T(3) || v11.y != T(8) || v11.z != T(15) || v11.w != T(24))
		return __LINE__;

	v11 = FVector4<T>(T(10), T(20), T(30), T(40));
	v11 *= T(2);
	if (v11.x != T(20) || v11.y != T(40) || v11.z != T(60) || v11.w != T(80))
		return __LINE__;

	// Note: /= operator uses reciprocal (1/a) which doesn't work for integer types
	// Only test for floating point types
	if constexpr (std::is_floating_point_v<T>)
	{
		v11 /= T(2);
		if (v11.x != T(10) || v11.y != T(20) || v11.z != T(30) || v11.w != T(40))
			return __LINE__;
	}

	// Equality operators
	FVector4<T> v12(T(3), T(4), T(5), T(6));
	FVector4<T> v13(T(3), T(4), T(5), T(6));
	FVector4<T> v14(T(5), T(6), T(7), T(8));

	if (!(v12 == v13))
		return __LINE__;
	if (v12 != v13)
		return __LINE__;
	if (v12 == v14)
		return __LINE__;
	if (!(v12 != v14))
		return __LINE__;

	// Array subscript operator
	if (v1[0] != T(3) || v1[1] != T(4) || v1[2] != T(5) || v1[3] != T(6))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector4_FloatMethods
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFVector4_FloatMethods()
{
	// IsZero
	FVector4<T> v1(T(1), T(2), T(3), T(4));
	FVector4<T> v2(T(0), T(0), T(0), T(0));
	if (v1.IsZero())
		return __LINE__;
	if (!v2.IsZero())
		return __LINE__;

	// GetXYZ / SetXYZ
	FVector4<T> v3(T(1), T(2), T(3), T(4));
	FVector3<T> xyz = v3.GetXYZ();
	if (xyz.x != T(1) || xyz.y != T(2) || xyz.z != T(3))
		return __LINE__;

	v3.SetXYZ(FVector3<T>(T(5), T(6), T(7)));
	if (v3.x != T(5) || v3.y != T(6) || v3.z != T(7) || v3.w != T(4))
		return __LINE__;

	// Dot4
	FVector4<T> v4(T(1), T(0), T(0), T(0));
	FVector4<T> v5(T(1), T(0), T(0), T(0));
	T dot1 = FVector4<T>::Dot4(v4, v5);
	if (dot1 != T(1))
		return __LINE__;

	FVector4<T> v6(T(0), T(1), T(0), T(0));
	T dot2 = FVector4<T>::Dot4(v4, v6);
	if (dot2 != T(0))
		return __LINE__;

	// Dot3 (FVector4, FVector4)
	FVector4<T> v7(T(1), T(0), T(0), T(5));
	FVector4<T> v8(T(1), T(0), T(0), T(10));
	T dot3 = FVector4<T>::Dot3(v7, v8);
	if (dot3 != T(1))
		return __LINE__;

	// Dot3 (FVector4, FVector3)
	FVector4<T> v9(T(2), T(3), T(4), T(1));
	FVector3<T> v10(T(1), T(0), T(0));
	T dot4 = FVector4<T>::Dot3(v9, v10);
	if (dot4 != T(2))
		return __LINE__;

	// Normalize3
	FVector4<T> v11(T(3), T(4), T(0), T(1));
	v11.Normalize3();
	T length = FMath::Sqrt(v11.x * v11.x + v11.y * v11.y + v11.z * v11.z);
	if (FMath::Abs(length - T(1)) > T(0.0001))
		return __LINE__;
	if (v11.w != T(1))
		return __LINE__;

	// Normalize3 static
	FVector4<T> v12 = FVector4<T>::Normalize3(FVector4<T>(T(3), T(4), T(0), T(2)));
	T length2 = FMath::Sqrt(v12.x * v12.x + v12.y * v12.y + v12.z * v12.z);
	if (FMath::Abs(length2 - T(1)) > T(0.0001))
		return __LINE__;
	if (v12.w != T(2))
		return __LINE__;

	// NormalizeW
	FVector4<T> v13(T(2), T(4), T(6), T(2));
	v13.NormalizeW();
	if (v13.x != T(1) || v13.y != T(2) || v13.z != T(3) || v13.w != T(1))
		return __LINE__;

	// NormalizeW static
	FVector4<T> v14 = FVector4<T>::NormalizeW(FVector4<T>(T(4), T(8), T(12), T(4)));
	if (v14.x != T(1) || v14.y != T(2) || v14.z != T(3) || v14.w != T(1))
		return __LINE__;

	// Clamp
	FVector4<T> v15(T(5), T(15), T(-5), T(20));
	FVector4<T> min(T(0), T(0), T(0), T(0));
	FVector4<T> max(T(10), T(10), T(10), T(10));
	FVector4<T> clamped = FVector4<T>::Clamp(v15, min, max);
	if (clamped.x != T(5) || clamped.y != T(10) || clamped.z != T(0) || clamped.w != T(10))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector2_float32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector2_float32()
{
	int Result = 0;

	Result = TestFVector2_Construction<float32>();
	if (Result != 0)
		return Result;

	Result = TestFVector2_Operators<float32>();
	if (Result != 0)
		return Result;

	Result = TestFVector2_FloatMethods<float32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector2<float32>", FUnitTest_FVector2_float32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector2_float64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector2_float64()
{
	int Result = 0;

	Result = TestFVector2_Construction<float64>();
	if (Result != 0)
		return Result;

	Result = TestFVector2_Operators<float64>();
	if (Result != 0)
		return Result;

	Result = TestFVector2_FloatMethods<float64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector2<float64>", FUnitTest_FVector2_float64);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector2_int32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector2_int32()
{
	int Result = 0;

	Result = TestFVector2_Construction<int32>();
	if (Result != 0)
		return Result;

	Result = TestFVector2_Operators<int32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector2<int32>", FUnitTest_FVector2_int32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector2_int64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector2_int64()
{
	int Result = 0;

	Result = TestFVector2_Construction<int64>();
	if (Result != 0)
		return Result;

	Result = TestFVector2_Operators<int64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector2<int64>", FUnitTest_FVector2_int64);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector3_float32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector3_float32()
{
	int Result = 0;

	Result = TestFVector3_Construction<float32>();
	if (Result != 0)
		return Result;

	Result = TestFVector3_Operators<float32>();
	if (Result != 0)
		return Result;

	Result = TestFVector3_FloatMethods<float32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector3<float32>", FUnitTest_FVector3_float32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector3_float64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector3_float64()
{
	int Result = 0;

	Result = TestFVector3_Construction<float64>();
	if (Result != 0)
		return Result;

	Result = TestFVector3_Operators<float64>();
	if (Result != 0)
		return Result;

	Result = TestFVector3_FloatMethods<float64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector3<float64>", FUnitTest_FVector3_float64);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector3_int32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector3_int32()
{
	int Result = 0;

	Result = TestFVector3_Construction<int32>();
	if (Result != 0)
		return Result;

	Result = TestFVector3_Operators<int32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector3<int32>", FUnitTest_FVector3_int32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector3_int64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector3_int64()
{
	int Result = 0;

	Result = TestFVector3_Construction<int64>();
	if (Result != 0)
		return Result;

	Result = TestFVector3_Operators<int64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector3<int64>", FUnitTest_FVector3_int64);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector4_float32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector4_float32()
{
	int Result = 0;

	Result = TestFVector4_Construction<float32>();
	if (Result != 0)
		return Result;

	Result = TestFVector4_Operators<float32>();
	if (Result != 0)
		return Result;

	Result = TestFVector4_FloatMethods<float32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector4<float32>", FUnitTest_FVector4_float32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector4_float64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector4_float64()
{
	int Result = 0;

	Result = TestFVector4_Construction<float64>();
	if (Result != 0)
		return Result;

	Result = TestFVector4_Operators<float64>();
	if (Result != 0)
		return Result;

	Result = TestFVector4_FloatMethods<float64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector4<float64>", FUnitTest_FVector4_float64);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector4_int32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector4_int32()
{
	int Result = 0;

	Result = TestFVector4_Construction<int32>();
	if (Result != 0)
		return Result;

	Result = TestFVector4_Operators<int32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector4<int32>", FUnitTest_FVector4_int32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FVector4_int64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FVector4_int64()
{
	int Result = 0;

	Result = TestFVector4_Construction<int64>();
	if (Result != 0)
		return Result;

	Result = TestFVector4_Operators<int64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FVector4<int64>", FUnitTest_FVector4_int64);
