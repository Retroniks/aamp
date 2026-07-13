// ----------------------------------------------------------------
// File: unittest_math_vector.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <type_traits>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/math.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFVector2
// Description:	Test all FVector2 functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFVector2()
{
	// ===== Construction =====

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
	T Arr[] = { T(7), T(8) };
	FVector2<T> v4(Arr);
	if (v4.x != T(7) || v4.y != T(8))
		return __LINE__;

	// Typecast constructor (only test for floating point types)
	if constexpr (std::is_floating_point_v<T>)
	{
		FVector2<int32> Vi(10, 20);
		FVector2<T> v5(Vi);
		if (v5.x != T(10) || v5.y != T(20))
			return __LINE__;
	}

	// ===== Operators =====

	FVector2<T> v1op(T(3), T(4));
	FVector2<T> v2op(T(1), T(2));

	// Unary minus
	FVector2<T> v3op = -v1op;
	if (v3op.x != T(-3) || v3op.y != T(-4))
		return __LINE__;

	// Addition
	FVector2<T> v4op = v1op + v2op;
	if (v4op.x != T(4) || v4op.y != T(6))
		return __LINE__;

	// Subtraction
	FVector2<T> v5op = v1op - v2op;
	if (v5op.x != T(2) || v5op.y != T(2))
		return __LINE__;

	// Component-wise multiplication
	FVector2<T> v6op = v1op * v2op;
	if (v6op.x != T(3) || v6op.y != T(8))
		return __LINE__;

	// Component-wise division
	FVector2<T> v7op = v1op / v2op;
	if (v7op.x != T(3) || v7op.y != T(2))
		return __LINE__;

	// Multiply vector by scalar
	FVector2<T> v8op = v1op * T(2);
	if (v8op.x != T(6) || v8op.y != T(8))
		return __LINE__;

	// Multiply scalar by vector
	FVector2<T> v9op = T(2) * v1op;
	if (v9op.x != T(6) || v9op.y != T(8))
		return __LINE__;

	// Divide vector by scalar
	FVector2<T> v10op = v1op / T(2);
	if (v10op.x != T(3) / T(2) || v10op.y != T(4) / T(2))
		return __LINE__;

	// Add and assign
	FVector2<T> v11op(T(3), T(4));
	v11op += v2op;
	if (v11op.x != T(4) || v11op.y != T(6))
		return __LINE__;

	// Subtract and assign
	v11op -= v2op;
	if (v11op.x != T(3) || v11op.y != T(4))
		return __LINE__;

	// Multiply and assign component-wise
	v11op *= v2op;
	if (v11op.x != T(3) || v11op.y != T(8))
		return __LINE__;

	// Multiply and assign by scalar
	v11op = FVector2<T>(T(10), T(20));
	v11op *= T(2);
	if (v11op.x != T(20) || v11op.y != T(40))
		return __LINE__;

	// Divide and assign by scalar
	if constexpr (std::is_floating_point_v<T>)
	{
		v11op /= T(2);
		if (v11op.x != T(10) || v11op.y != T(20))
			return __LINE__;
	}

	// Compare equality
	FVector2<T> v12op(T(3), T(4));
	FVector2<T> v13op(T(3), T(4));
	FVector2<T> v14op(T(5), T(6));

	if (!(v12op == v13op))
		return __LINE__;

	// Compare inequality
	if (v12op != v13op)
		return __LINE__;
	if (v12op == v14op)
		return __LINE__;
	if (!(v12op != v14op))
		return __LINE__;

	// Assign vector
	FVector2<T> v15op;
	v15op = v1op;
	if (v15op.x != T(3) || v15op.y != T(4))
		return __LINE__;

	// Access component by index
	if (v1op[0] != T(3) || v1op[1] != T(4))
		return __LINE__;

	// Access component by index (const)
	const FVector2<T> v16op(T(7), T(8));
	if (v16op[0] != T(7) || v16op[1] != T(8))
		return __LINE__;

	// ===== Static Methods =====

	if constexpr (std::is_floating_point_v<T>)
	{
		const T Epsilon = T(0.0001);

		// Dot
		FVector2<T> v1f(T(1), T(0));
		FVector2<T> v2f(T(0), T(1));
		T Dot1 = FVector2<T>::Dot(v1f, v2f);
		if (Dot1 != T(0))
			return __LINE__;

		T Dot2 = FVector2<T>::Dot(v1f, v1f);
		if (Dot2 != T(1))
			return __LINE__;

		// Length
		FVector2<T> v3f(T(3), T(4));
		T Length = FVector2<T>::Length(v3f);
		if (FMath::Abs(Length - T(5)) > Epsilon)
			return __LINE__;

		// LengthSqr
		T LengthSqr = FVector2<T>::LengthSqr(v3f);
		if (LengthSqr != T(25))
			return __LINE__;

		// Distance
		FVector2<T> v4f(T(0), T(0));
		T Distance = FVector2<T>::Distance(v3f, v4f);
		if (FMath::Abs(Distance - T(5)) > Epsilon)
			return __LINE__;

		// DistanceSqr
		T DistanceSqr = FVector2<T>::DistanceSqr(v3f, v4f);
		if (DistanceSqr != T(25))
			return __LINE__;

		// Normalize
		FVector2<T> v5f(T(3), T(4));
		FVector2<T> v6f = FVector2<T>::Normalize(v5f);
		if (!FVector2<T>::IsNormalized(v6f))
			return __LINE__;

		// NormalizeSafe
		FVector2<T> v7f(T(0), T(0));
		FVector2<T> v8f = FVector2<T>::NormalizeSafe(v7f);
		if (!FVector2<T>::IsZero(v8f))
			return __LINE__;

		FVector2<T> v9f(T(3), T(4));
		FVector2<T> v10f = FVector2<T>::NormalizeSafe(v9f);
		if (!FVector2<T>::IsNormalized(v10f))
			return __LINE__;

		// Reflect
		FVector2<T> v11f(T(1), T(-1));
		v11f = FVector2<T>::Normalize(v11f);
		FVector2<T> v12f(T(0), T(1));
		FVector2<T> v13f = FVector2<T>::Reflect(v11f, v12f);
		FVector2<T> v14f(v11f.x, -v11f.y);
		if (FMath::Abs(v13f.x - v14f.x) > Epsilon ||
			FMath::Abs(v13f.y - v14f.y) > Epsilon)
			return __LINE__;

		// Project
		FVector2<T> v15f(T(3), T(4));
		FVector2<T> v16f(T(1), T(0));
		FVector2<T> v17f = FVector2<T>::Project(v15f, v16f);
		if (FMath::Abs(v17f.x - T(3)) > Epsilon ||
			FMath::Abs(v17f.y - T(0)) > Epsilon)
			return __LINE__;

		// Rcp
		FVector2<T> v18f(T(2), T(4));
		FVector2<T> v19f = FVector2<T>::Rcp(v18f);
		if (FMath::Abs(v19f.x - T(1) / T(2)) > Epsilon ||
			FMath::Abs(v19f.y - T(1) / T(4)) > Epsilon)
			return __LINE__;

		// Min
		FVector2<T> v20f(T(5), T(15));
		FVector2<T> v21f(T(10), T(10));
		FVector2<T> MinF = FVector2<T>::Min(v20f, v21f);
		if (MinF.x != T(5) || MinF.y != T(10))
			return __LINE__;

		// Max
		FVector2<T> MaxF = FVector2<T>::Max(v20f, v21f);
		if (MaxF.x != T(10) || MaxF.y != T(15))
			return __LINE__;

		// Clamp
		FVector2<T> v22f(T(5), T(15));
		FVector2<T> v23f(T(0), T(0));
		FVector2<T> v24f(T(10), T(10));
		FVector2<T> ClampedF = FVector2<T>::Clamp(v22f, v23f, v24f);
		if (ClampedF.x != T(5) || ClampedF.y != T(10))
			return __LINE__;

		// IsZero
		FVector2<T> v25f(T(1), T(2));
		FVector2<T> v26f(T(0), T(0));
		if (FVector2<T>::IsZero(v25f))
			return __LINE__;
		if (!FVector2<T>::IsZero(v26f))
			return __LINE__;

		// IsNormalized
		FVector2<T> v27f(T(1), T(0));
		FVector2<T> v28f(T(2), T(0));
		if (!FVector2<T>::IsNormalized(v27f))
			return __LINE__;
		if (FVector2<T>::IsNormalized(v28f))
			return __LINE__;

		// IsOrthogonal
		FVector2<T> v29f(T(1), T(0));
		FVector2<T> v30f(T(0), T(1));
		FVector2<T> v31f(T(1), T(0));
		if (!FVector2<T>::IsOrthogonal(v29f, v30f))
			return __LINE__;
		if (FVector2<T>::IsOrthogonal(v29f, v31f))
			return __LINE__;

		// IsAlmostEqual
		FVector2<T> v32f(T(1), T(2));
		FVector2<T> v33f(T(1), T(2));
		FVector2<T> v34f(T(1) + T(0.05), T(2) - T(0.05));
		FVector2<T> v35f(T(1), T(2) + T(0.2));
		if (!FVector2<T>::IsAlmostEqual(v32f, v33f))
			return __LINE__;
		if (!FVector2<T>::IsAlmostEqual(v32f, v34f, T(0.1)))
			return __LINE__;
		if (FVector2<T>::IsAlmostEqual(v32f, v35f, T(0.1)))
			return __LINE__;
	}

	// ===== Integer Methods =====

	// Min
	FVector2<T> v1i(T(5), T(15));
	FVector2<T> v2i(T(10), T(10));
	FVector2<T> Min = FVector2<T>::Min(v1i, v2i);
	if (Min.x != T(5) || Min.y != T(10))
		return __LINE__;

	// Max
	FVector2<T> Max = FVector2<T>::Max(v1i, v2i);
	if (Max.x != T(10) || Max.y != T(15))
		return __LINE__;

	// Clamp
	FVector2<T> v3i(T(5), T(15));
	FVector2<T> MinBounds(T(0), T(0));
	FVector2<T> MaxBounds(T(10), T(10));
	FVector2<T> Clamped = FVector2<T>::Clamp(v3i, MinBounds, MaxBounds);
	if (Clamped.x != T(5) || Clamped.y != T(10))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector3
// Description:	Test all FVector3 functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFVector3()
{
	// ===== Construction =====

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
	T Arr[] = { T(7), T(8), T(9) };
	FVector3<T> v4(Arr);
	if (v4.x != T(7) || v4.y != T(8) || v4.z != T(9))
		return __LINE__;

	// Typecast constructor (only test for floating point types)
	if constexpr (std::is_floating_point_v<T>)
	{
		FVector3<int32> Vi(10, 20, 30);
		FVector3<T> v5(Vi);
		if (v5.x != T(10) || v5.y != T(20) || v5.z != T(30))
			return __LINE__;
	}

	// ===== Operators =====

	FVector3<T> v1op(T(3), T(4), T(5));
	FVector3<T> v2op(T(1), T(2), T(3));

	// Unary minus
	FVector3<T> v3op = -v1op;
	if (v3op.x != T(-3) || v3op.y != T(-4) || v3op.z != T(-5))
		return __LINE__;

	// Addition
	FVector3<T> v4op = v1op + v2op;
	if (v4op.x != T(4) || v4op.y != T(6) || v4op.z != T(8))
		return __LINE__;

	// Subtraction
	FVector3<T> v5op = v1op - v2op;
	if (v5op.x != T(2) || v5op.y != T(2) || v5op.z != T(2))
		return __LINE__;

	// Component-wise multiplication
	FVector3<T> v6op = v1op * v2op;
	if (v6op.x != T(3) || v6op.y != T(8) || v6op.z != T(15))
		return __LINE__;

	// Component-wise division
	FVector3<T> v7op = v1op / v2op;
	if (v7op.x != T(3) || v7op.y != T(2) || v7op.z != T(5) / T(3))
		return __LINE__;

	// Multiply vector by scalar
	FVector3<T> v8op = v1op * T(2);
	if (v8op.x != T(6) || v8op.y != T(8) || v8op.z != T(10))
		return __LINE__;

	FVector3<T> v9op = T(2) * v1op;
	if (v9op.x != T(6) || v9op.y != T(8) || v9op.z != T(10))
		return __LINE__;

	// Divide vector by scalar
	FVector3<T> v10op = v1op / T(2);
	if (v10op.x != T(3) / T(2) || v10op.y != T(4) / T(2) || v10op.z != T(5) / T(2))
		return __LINE__;

	// Add and assign
	FVector3<T> v11op(T(3), T(4), T(5));
	v11op += v2op;
	if (v11op.x != T(4) || v11op.y != T(6) || v11op.z != T(8))
		return __LINE__;

	// Subtract and assign
	v11op -= v2op;
	if (v11op.x != T(3) || v11op.y != T(4) || v11op.z != T(5))
		return __LINE__;

	// Multiply and assign component-wise
	v11op *= v2op;
	if (v11op.x != T(3) || v11op.y != T(8) || v11op.z != T(15))
		return __LINE__;

	// Multiply and assign by scalar
	v11op = FVector3<T>(T(10), T(20), T(30));
	v11op *= T(2);
	if (v11op.x != T(20) || v11op.y != T(40) || v11op.z != T(60))
		return __LINE__;

	// Divide and assign by scalar
	if constexpr (std::is_floating_point_v<T>)
	{
		v11op /= T(2);
		if (v11op.x != T(10) || v11op.y != T(20) || v11op.z != T(30))
			return __LINE__;
	}

	// Compare equality
	FVector3<T> v12op(T(3), T(4), T(5));
	FVector3<T> v13op(T(3), T(4), T(5));
	FVector3<T> v14op(T(5), T(6), T(7));

	if (!(v12op == v13op))
		return __LINE__;
	if (v12op != v13op)
		return __LINE__;
	if (v12op == v14op)
		return __LINE__;
	if (!(v12op != v14op))
		return __LINE__;

	// Assign vector
	FVector3<T> v15op;
	v15op = v1op;
	if (v15op.x != T(3) || v15op.y != T(4) || v15op.z != T(5))
		return __LINE__;

	// Access component by index
	if (v1op[0] != T(3) || v1op[1] != T(4) || v1op[2] != T(5))
		return __LINE__;

	// Access component by index (const)
	const FVector3<T> v16op(T(7), T(8), T(9));
	if (v16op[0] != T(7) || v16op[1] != T(8) || v16op[2] != T(9))
		return __LINE__;

	// ===== Static Methods =====

	if constexpr (std::is_floating_point_v<T>)
	{
		const T Epsilon = T(0.0001);

		// Dot
		FVector3<T> v1f(T(1), T(0), T(0));
		FVector3<T> v2f(T(0), T(1), T(0));
		T Dot1 = FVector3<T>::Dot(v1f, v2f);
		if (Dot1 != T(0))
			return __LINE__;

		T Dot2 = FVector3<T>::Dot(v1f, v1f);
		if (Dot2 != T(1))
			return __LINE__;

		// Length
		FVector3<T> v3f(T(2), T(3), T(6));
		T Length = FVector3<T>::Length(v3f);
		if (FMath::Abs(Length - T(7)) > Epsilon)
			return __LINE__;

		// LengthSqr
		T LengthSqr = FVector3<T>::LengthSqr(v3f);
		if (LengthSqr != T(49))
			return __LINE__;

		// Distance
		FVector3<T> v4f(T(0), T(0), T(0));
		T Distance = FVector3<T>::Distance(v3f, v4f);
		if (FMath::Abs(Distance - T(7)) > Epsilon)
			return __LINE__;

		// DistanceSqr
		T DistanceSqr = FVector3<T>::DistanceSqr(v3f, v4f);
		if (DistanceSqr != T(49))
			return __LINE__;

		// Cross
		FVector3<T> v5f(T(1), T(0), T(0));
		FVector3<T> v6f(T(0), T(1), T(0));
		FVector3<T> Cross = FVector3<T>::Cross(v5f, v6f);
		if (Cross.x != T(0) || Cross.y != T(0) || Cross.z != T(1))
			return __LINE__;

		// Normalize (without output length)
		FVector3<T> v7f(T(2), T(3), T(6));
		FVector3<T> v8f = FVector3<T>::Normalize(v7f);
		if (!FVector3<T>::IsNormalized(v8f))
			return __LINE__;

		// Normalize (with output length)
		FVector3<T> v9f(T(2), T(3), T(6));
		T OutLength;
		FVector3<T> v10f = FVector3<T>::Normalize(v9f, OutLength);
		if (FMath::Abs(OutLength - T(7)) > Epsilon)
			return __LINE__;
		if (!FVector3<T>::IsNormalized(v10f))
			return __LINE__;

		// NormalizeSafe
		FVector3<T> v11f(T(0), T(0), T(0));
		FVector3<T> v12f = FVector3<T>::NormalizeSafe(v11f);
		if (!FVector3<T>::IsZero(v12f))
			return __LINE__;

		FVector3<T> v13f(T(3), T(4), T(0));
		FVector3<T> v14f = FVector3<T>::NormalizeSafe(v13f);
		if (!FVector3<T>::IsNormalized(v14f))
			return __LINE__;

		// OrthoNormalize
		FVector3<T> v15f(T(1), T(0.5), T(0));
		FVector3<T> v16f(T(1), T(0), T(0));
		FVector3<T> v17f = FVector3<T>::OrthoNormalize(v15f, v16f);
		T DotOrtho = FVector3<T>::Dot(v17f, v16f);
		if (FMath::Abs(DotOrtho) > Epsilon)
			return __LINE__;
		if (!FVector3<T>::IsNormalized(v17f))
			return __LINE__;

		// Reflect
		FVector3<T> v18f(T(1), T(-1), T(0));
		v18f = FVector3<T>::Normalize(v18f);
		FVector3<T> v19f(T(0), T(1), T(0));
		FVector3<T> v20f = FVector3<T>::Reflect(v18f, v19f);
		FVector3<T> v21f(v18f.x, -v18f.y, v18f.z);
		if (FMath::Abs(v20f.x - v21f.x) > Epsilon ||
			FMath::Abs(v20f.y - v21f.y) > Epsilon ||
			FMath::Abs(v20f.z - v21f.z) > Epsilon)
			return __LINE__;

		// Project
		FVector3<T> v22f(T(3), T(4), T(5));
		FVector3<T> v23f(T(1), T(0), T(0));
		FVector3<T> v24f = FVector3<T>::Project(v22f, v23f);
		if (FMath::Abs(v24f.x - T(3)) > Epsilon ||
			FMath::Abs(v24f.y - T(0)) > Epsilon ||
			FMath::Abs(v24f.z - T(0)) > Epsilon)
			return __LINE__;

		// Rcp
		FVector3<T> v25f(T(2), T(4), T(5));
		FVector3<T> v26f = FVector3<T>::Rcp(v25f);
		if (FMath::Abs(v26f.x - T(1) / T(2)) > Epsilon ||
			FMath::Abs(v26f.y - T(1) / T(4)) > Epsilon ||
			FMath::Abs(v26f.z - T(1) / T(5)) > Epsilon)
			return __LINE__;

		// Min
		FVector3<T> v27f(T(5), T(15), T(-5));
		FVector3<T> v28f(T(10), T(10), T(0));
		FVector3<T> MinF = FVector3<T>::Min(v27f, v28f);
		if (MinF.x != T(5) || MinF.y != T(10) || MinF.z != T(-5))
			return __LINE__;

		// Max
		FVector3<T> MaxF = FVector3<T>::Max(v27f, v28f);
		if (MaxF.x != T(10) || MaxF.y != T(15) || MaxF.z != T(0))
			return __LINE__;

		// Clamp
		FVector3<T> v29f(T(5), T(15), T(-5));
		FVector3<T> v30f(T(0), T(0), T(0));
		FVector3<T> v31f(T(10), T(10), T(10));
		FVector3<T> ClampedF = FVector3<T>::Clamp(v29f, v30f, v31f);
		if (ClampedF.x != T(5) || ClampedF.y != T(10) || ClampedF.z != T(0))
			return __LINE__;

		// IsZero
		FVector3<T> v32f(T(1), T(2), T(3));
		FVector3<T> v33f(T(0), T(0), T(0));
		if (FVector3<T>::IsZero(v32f))
			return __LINE__;
		if (!FVector3<T>::IsZero(v33f))
			return __LINE__;

		// IsNormalized
		FVector3<T> v34f(T(1), T(0), T(0));
		FVector3<T> v35f(T(2), T(0), T(0));
		if (!FVector3<T>::IsNormalized(v34f))
			return __LINE__;
		if (FVector3<T>::IsNormalized(v35f))
			return __LINE__;

		// IsOrthogonal
		FVector3<T> v36f(T(1), T(0), T(0));
		FVector3<T> v37f(T(0), T(1), T(0));
		FVector3<T> v38f(T(1), T(0), T(0));
		if (!FVector3<T>::IsOrthogonal(v36f, v37f))
			return __LINE__;
		if (FVector3<T>::IsOrthogonal(v36f, v38f))
			return __LINE__;

		// IsAlmostEqual
		FVector3<T> v39f(T(1), T(2), T(3));
		FVector3<T> v40f(T(1), T(2), T(3));
		FVector3<T> v41f(T(1) + T(0.05), T(2) - T(0.05), T(3) + T(0.05));
		FVector3<T> v42f(T(1), T(2), T(3) + T(0.2));
		if (!FVector3<T>::IsAlmostEqual(v39f, v40f))
			return __LINE__;
		if (!FVector3<T>::IsAlmostEqual(v39f, v41f, T(0.1)))
			return __LINE__;
		if (FVector3<T>::IsAlmostEqual(v39f, v42f, T(0.1)))
			return __LINE__;
	}

	// ===== Integer Methods =====

	// Min
	FVector3<T> v1i(T(5), T(15), T(-5));
	FVector3<T> v2i(T(10), T(10), T(0));
	FVector3<T> Min = FVector3<T>::Min(v1i, v2i);
	if (Min.x != T(5) || Min.y != T(10) || Min.z != T(-5))
		return __LINE__;

	// Max
	FVector3<T> Max = FVector3<T>::Max(v1i, v2i);
	if (Max.x != T(10) || Max.y != T(15) || Max.z != T(0))
		return __LINE__;

	// Clamp
	FVector3<T> v3i(T(5), T(15), T(-5));
	FVector3<T> MinBounds(T(0), T(0), T(0));
	FVector3<T> MaxBounds(T(10), T(10), T(10));
	FVector3<T> Clamped = FVector3<T>::Clamp(v3i, MinBounds, MaxBounds);
	if (Clamped.x != T(5) || Clamped.y != T(10) || Clamped.z != T(0))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFVector4
// Description:	Test all FVector4 functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFVector4()
{
	// ===== Construction =====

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
	T Arr[] = { T(7), T(8), T(9), T(10) };
	FVector4<T> v5(Arr);
	if (v5.x != T(7) || v5.y != T(8) || v5.z != T(9) || v5.w != T(10))
		return __LINE__;

	// FVector3 + w constructor
	FVector3<T> v3d(T(1), T(2), T(3));
	FVector4<T> v6(v3d, T(4));
	if (v6.x != T(1) || v6.y != T(2) || v6.z != T(3) || v6.w != T(4))
		return __LINE__;

	// FVector3 constructor (w defaults to 1)
	FVector4<T> v7(v3d);
	if (v7.x != T(1) || v7.y != T(2) || v7.z != T(3) || v7.w != T(1))
		return __LINE__;

	// Typecast constructor (only test for floating point types)
	if constexpr (std::is_floating_point_v<T>)
	{
		FVector4<int32> Vi(10, 20, 30, 40);
		FVector4<T> v8(Vi);
		if (v8.x != T(10) || v8.y != T(20) || v8.z != T(30) || v8.w != T(40))
			return __LINE__;
	}

	// ===== Operators =====

	FVector4<T> v1op(T(3), T(4), T(5), T(6));
	FVector4<T> v2op(T(1), T(2), T(3), T(4));

	// Unary minus
	FVector4<T> v3op = -v1op;
	if (v3op.x != T(-3) || v3op.y != T(-4) || v3op.z != T(-5) || v3op.w != T(-6))
		return __LINE__;

	// Addition
	FVector4<T> v4op = v1op + v2op;
	if (v4op.x != T(4) || v4op.y != T(6) || v4op.z != T(8) || v4op.w != T(10))
		return __LINE__;

	// Subtraction
	FVector4<T> v5op = v1op - v2op;
	if (v5op.x != T(2) || v5op.y != T(2) || v5op.z != T(2) || v5op.w != T(2))
		return __LINE__;

	// Component-wise multiplication
	FVector4<T> v6op = v1op * v2op;
	if (v6op.x != T(3) || v6op.y != T(8) || v6op.z != T(15) || v6op.w != T(24))
		return __LINE__;

	// Component-wise division
	FVector4<T> v7op = v1op / v2op;
	if (v7op.x != T(3) || v7op.y != T(2) || v7op.z != T(5) / T(3) || v7op.w != T(6) / T(4))
		return __LINE__;

	// Add and assign
	FVector4<T> v8op(T(3), T(4), T(5), T(6));
	v8op += v2op;
	if (v8op.x != T(4) || v8op.y != T(6) || v8op.z != T(8) || v8op.w != T(10))
		return __LINE__;

	// Subtract and assign
	v8op -= v2op;
	if (v8op.x != T(3) || v8op.y != T(4) || v8op.z != T(5) || v8op.w != T(6))
		return __LINE__;

	// Multiply and assign component-wise
	v8op *= v2op;
	if (v8op.x != T(3) || v8op.y != T(8) || v8op.z != T(15) || v8op.w != T(24))
		return __LINE__;

	// Multiply and assign by scalar
	v8op = FVector4<T>(T(10), T(20), T(30), T(40));
	v8op *= T(2);
	if (v8op.x != T(20) || v8op.y != T(40) || v8op.z != T(60) || v8op.w != T(80))
		return __LINE__;

	// Divide and assign by scalar
	if constexpr (std::is_floating_point_v<T>)
	{
		v8op /= T(2);
		if (v8op.x != T(10) || v8op.y != T(20) || v8op.z != T(30) || v8op.w != T(40))
			return __LINE__;
	}

	// Compare equality
	FVector4<T> v9op(T(3), T(4), T(5), T(6));
	FVector4<T> v10op(T(3), T(4), T(5), T(6));
	FVector4<T> v11op(T(5), T(6), T(7), T(8));

	if (!(v9op == v10op))
		return __LINE__;

	// Compare inequality
	if (v9op != v10op)
		return __LINE__;
	if (v9op == v11op)
		return __LINE__;
	if (!(v9op != v11op))
		return __LINE__;

	// Assign vector
	FVector4<T> v12op;
	v12op = v1op;
	if (v12op.x != T(3) || v12op.y != T(4) || v12op.z != T(5) || v12op.w != T(6))
		return __LINE__;

	// Access component by index
	if (v1op[0] != T(3) || v1op[1] != T(4) || v1op[2] != T(5) || v1op[3] != T(6))
		return __LINE__;

	// Access component by index (const)
	const FVector4<T> v13op(T(7), T(8), T(9), T(10));
	if (v13op[0] != T(7) || v13op[1] != T(8) || v13op[2] != T(9) || v13op[3] != T(10))
		return __LINE__;

	// Multiply vector by scalar
	FVector4<T> v14op = v1op * T(2);
	if (v14op.x != T(6) || v14op.y != T(8) || v14op.z != T(10) || v14op.w != T(12))
		return __LINE__;

	// Multiply scalar by vector
	FVector4<T> v15op = T(2) * v1op;
	if (v15op.x != T(6) || v15op.y != T(8) || v15op.z != T(10) || v15op.w != T(12))
		return __LINE__;

	// Divide vector by scalar
	FVector4<T> v16op = v1op / T(2);
	if (v16op.x != T(3) / T(2) || v16op.y != T(4) / T(2) || v16op.z != T(5) / T(2) || v16op.w != T(6) / T(2))
		return __LINE__;

	// ===== Static Methods =====

	if constexpr (std::is_floating_point_v<T>)
	{
		const T Epsilon = T(0.0001);

		// Dot3 (FVector4, FVector3)
		FVector4<T> v1f(T(2), T(3), T(4), T(1));
		FVector3<T> v2f(T(1), T(0), T(0));
		T Dot1 = FVector4<T>::Dot3(v1f, v2f);
		if (Dot1 != T(2))
			return __LINE__;

		// Dot3 (FVector4, FVector4)
		FVector4<T> v3f(T(1), T(0), T(0), T(5));
		FVector4<T> v4f(T(1), T(0), T(0), T(10));
		T Dot2 = FVector4<T>::Dot3(v3f, v4f);
		if (Dot2 != T(1))
			return __LINE__;

		// Dot4
		FVector4<T> v5f(T(1), T(0), T(0), T(0));
		FVector4<T> v6f(T(1), T(0), T(0), T(0));
		T Dot3 = FVector4<T>::Dot4(v5f, v6f);
		if (Dot3 != T(1))
			return __LINE__;

		FVector4<T> v7f(T(0), T(1), T(0), T(0));
		T Dot4 = FVector4<T>::Dot4(v5f, v7f);
		if (Dot4 != T(0))
			return __LINE__;

		// Length3
		FVector4<T> v8f(T(3), T(4), T(0), T(100));
		T Length3 = FVector4<T>::Length3(v8f);
		if (FMath::Abs(Length3 - T(5)) > Epsilon)
			return __LINE__;

		// LengthSqr3
		T Length3Sqr = FVector4<T>::LengthSqr3(v8f);
		if (Length3Sqr != T(25))
			return __LINE__;

		// Distance3
		FVector4<T> v9f(T(0), T(0), T(0), T(0));
		T Distance = FVector4<T>::Distance3(v8f, v9f);
		if (FMath::Abs(Distance - T(5)) > Epsilon)
			return __LINE__;

		// DistanceSqr3
		T DistanceSqr = FVector4<T>::DistanceSqr3(v8f, v9f);
		if (DistanceSqr != T(25))
			return __LINE__;

		// Cross3
		FVector4<T> v10f(T(1), T(0), T(0), T(5));
		FVector4<T> v11f(T(0), T(1), T(0), T(10));
		FVector4<T> Cross = FVector4<T>::Cross3(v10f, v11f);
		if (Cross.x != T(0) || Cross.y != T(0) || Cross.z != T(1))
			return __LINE__;

		// Normalize3 (without output length)
		FVector4<T> v12f(T(3), T(4), T(0), T(1));
		FVector4<T> v13f = FVector4<T>::Normalize3(v12f);
		T Length2 = FMath::Sqrt(v13f.x * v13f.x + v13f.y * v13f.y + v13f.z * v13f.z);
		if (FMath::Abs(Length2 - T(1)) > Epsilon)
			return __LINE__;
		if (v13f.w != T(1))
			return __LINE__;

		// Normalize3 (with output length)
		FVector4<T> v14f(T(2), T(3), T(6), T(5));
		T OutLength;
		FVector4<T> v15f = FVector4<T>::Normalize3(v14f, OutLength);
		if (FMath::Abs(OutLength - T(7)) > Epsilon)
			return __LINE__;
		T Length3a = FMath::Sqrt(v15f.x * v15f.x + v15f.y * v15f.y + v15f.z * v15f.z);
		if (FMath::Abs(Length3a - T(1)) > Epsilon)
			return __LINE__;
		if (v15f.w != T(5))
			return __LINE__;

		// NormalizeSafe3
		FVector4<T> v16f(T(0), T(0), T(0), T(2));
		FVector4<T> v17f = FVector4<T>::NormalizeSafe3(v16f);
		if (v17f.x != T(0) || v17f.y != T(0) || v17f.z != T(0) || v17f.w != T(2))
			return __LINE__;

		FVector4<T> v18f(T(3), T(4), T(0), T(7));
		FVector4<T> v19f = FVector4<T>::NormalizeSafe3(v18f);
		T Length4 = FMath::Sqrt(v19f.x * v19f.x + v19f.y * v19f.y + v19f.z * v19f.z);
		if (FMath::Abs(Length4 - T(1)) > Epsilon)
			return __LINE__;
		if (v19f.w != T(7))
			return __LINE__;

		// OrthoNormalize3
		FVector4<T> v20f(T(1), T(0.5), T(0), T(3));
		FVector4<T> v21f(T(1), T(0), T(0), T(8));
		FVector4<T> v22f = FVector4<T>::OrthoNormalize3(v20f, v21f);
		T DotOrtho = FVector4<T>::Dot3(v22f, v21f);
		if (FMath::Abs(DotOrtho) > Epsilon)
			return __LINE__;
		T LengthOrtho = FMath::Sqrt(v22f.x * v22f.x + v22f.y * v22f.y + v22f.z * v22f.z);
		if (FMath::Abs(LengthOrtho - T(1)) > Epsilon)
			return __LINE__;

		// Reflect3
		FVector4<T> v23f(T(1), T(-1), T(0), T(5));
		v23f = FVector4<T>::Normalize3(v23f);
		FVector4<T> v24f(T(0), T(1), T(0), T(2));
		FVector4<T> v25f = FVector4<T>::Reflect3(v23f, v24f);
		FVector4<T> v26f(v23f.x, -v23f.y, v23f.z, v23f.w);
		if (FMath::Abs(v25f.x - v26f.x) > Epsilon ||
			FMath::Abs(v25f.y - v26f.y) > Epsilon ||
			FMath::Abs(v25f.z - v26f.z) > Epsilon)
			return __LINE__;

		// Project3
		FVector4<T> v27f(T(3), T(4), T(5), T(2));
		FVector4<T> v28f(T(1), T(0), T(0), T(6));
		FVector4<T> v29f = FVector4<T>::Project3(v27f, v28f);
		if (FMath::Abs(v29f.x - T(3)) > Epsilon ||
			FMath::Abs(v29f.y - T(0)) > Epsilon ||
			FMath::Abs(v29f.z - T(0)) > Epsilon)
			return __LINE__;

		// Rcp
		FVector4<T> v30f(T(2), T(4), T(5), T(10));
		FVector4<T> v31f = FVector4<T>::Rcp(v30f);
		if (FMath::Abs(v31f.x - T(1) / T(2)) > Epsilon ||
			FMath::Abs(v31f.y - T(1) / T(4)) > Epsilon ||
			FMath::Abs(v31f.z - T(1) / T(5)) > Epsilon ||
			FMath::Abs(v31f.w - T(1) / T(10)) > Epsilon)
			return __LINE__;

		// Rcp3
		FVector4<T> v32f(T(2), T(4), T(5), T(10));
		FVector4<T> v33f = FVector4<T>::Rcp3(v32f);
		if (FMath::Abs(v33f.x - T(1) / T(2)) > Epsilon ||
			FMath::Abs(v33f.y - T(1) / T(4)) > Epsilon ||
			FMath::Abs(v33f.z - T(1) / T(5)) > Epsilon ||
			v33f.w != T(10))
			return __LINE__;

		// NormalizeW
		FVector4<T> v34f(T(2), T(4), T(6), T(2));
		FVector4<T> v35f = FVector4<T>::NormalizeW(v34f);
		if (v35f.x != T(1) || v35f.y != T(2) || v35f.z != T(3) || v35f.w != T(1))
			return __LINE__;

		// ReplaceW
		FVector4<T> vRW(T(1), T(2), T(3), T(4));
		FVector4<T> vRWResult = FVector4<T>::ReplaceW(vRW, T(99));
		if (vRWResult.x != T(1) || vRWResult.y != T(2) || vRWResult.z != T(3) || vRWResult.w != T(99))
			return __LINE__;
		if (vRW.w != T(4))
			return __LINE__;

		// Min
		FVector4<T> v36f(T(5), T(15), T(-5), T(20));
		FVector4<T> v37f(T(10), T(10), T(0), T(15));
		FVector4<T> MinF = FVector4<T>::Min(v36f, v37f);
		if (MinF.x != T(5) || MinF.y != T(10) || MinF.z != T(-5) || MinF.w != T(15))
			return __LINE__;

		// Max
		FVector4<T> MaxF = FVector4<T>::Max(v36f, v37f);
		if (MaxF.x != T(10) || MaxF.y != T(15) || MaxF.z != T(0) || MaxF.w != T(20))
			return __LINE__;

		// Clamp
		FVector4<T> v38f(T(5), T(15), T(-5), T(20));
		FVector4<T> v39f(T(0), T(0), T(0), T(0));
		FVector4<T> v40f(T(10), T(10), T(10), T(10));
		FVector4<T> ClampedF = FVector4<T>::Clamp(v38f, v39f, v40f);
		if (ClampedF.x != T(5) || ClampedF.y != T(10) || ClampedF.z != T(0) || ClampedF.w != T(10))
			return __LINE__;

		// ToVector3
		FVector4<T> v41f(T(1), T(2), T(3), T(4));
		FVector3<T> Xyz = FVector4<T>::ToVector3(v41f);
		if (Xyz.x != T(1) || Xyz.y != T(2) || Xyz.z != T(3))
			return __LINE__;

		// IsZero
		FVector4<T> v42f(T(1), T(2), T(3), T(4));
		FVector4<T> v43f(T(0), T(0), T(0), T(0));
		if (FVector4<T>::IsZero(v42f))
			return __LINE__;
		if (!FVector4<T>::IsZero(v43f))
			return __LINE__;

		// IsZero3
		FVector4<T> v44f(T(0), T(0), T(0), T(5));
		FVector4<T> v45f(T(1), T(0), T(0), T(0));
		if (!FVector4<T>::IsZero3(v44f))
			return __LINE__;
		if (FVector4<T>::IsZero3(v45f))
			return __LINE__;

		// IsNormalized3
		FVector4<T> v46f(T(1), T(0), T(0), T(5));
		FVector4<T> v47f(T(2), T(0), T(0), T(1));
		if (!FVector4<T>::IsNormalized3(v46f))
			return __LINE__;
		if (FVector4<T>::IsNormalized3(v47f))
			return __LINE__;

		// IsOrthogonal3
		FVector4<T> v48f(T(1), T(0), T(0), T(3));
		FVector4<T> v49f(T(0), T(1), T(0), T(7));
		FVector4<T> v50f(T(1), T(0), T(0), T(2));
		if (!FVector4<T>::IsOrthogonal3(v48f, v49f))
			return __LINE__;
		if (FVector4<T>::IsOrthogonal3(v48f, v50f))
			return __LINE__;

		// IsAlmostEqual
		FVector4<T> v51f(T(1), T(2), T(3), T(4));
		FVector4<T> v52f(T(1), T(2), T(3), T(4));
		FVector4<T> v53f(T(1) + T(0.05), T(2) - T(0.05), T(3) + T(0.05), T(4) - T(0.05));
		FVector4<T> v54f(T(1), T(2), T(3), T(4) + T(0.2));
		if (!FVector4<T>::IsAlmostEqual(v51f, v52f))
			return __LINE__;
		if (!FVector4<T>::IsAlmostEqual(v51f, v53f, T(0.1)))
			return __LINE__;
		if (FVector4<T>::IsAlmostEqual(v51f, v54f, T(0.1)))
			return __LINE__;

		// IsAlmostEqual3
		FVector4<T> v55f(T(1), T(2), T(3), T(4));
		FVector4<T> v56f(T(1) + T(0.05), T(2) - T(0.05), T(3) + T(0.05), T(400));
		FVector4<T> v57f(T(1), T(2), T(3) + T(0.2), T(4));
		if (!FVector4<T>::IsAlmostEqual3(v55f, v56f, T(0.1)))
			return __LINE__;
		if (FVector4<T>::IsAlmostEqual3(v55f, v57f, T(0.1)))
			return __LINE__;
	}

	// ===== Integer Methods =====

	// Min
	FVector4<T> v1i(T(5), T(15), T(-5), T(20));
	FVector4<T> v2i(T(10), T(10), T(0), T(15));
	FVector4<T> Min = FVector4<T>::Min(v1i, v2i);
	if (Min.x != T(5) || Min.y != T(10) || Min.z != T(-5) || Min.w != T(15))
		return __LINE__;

	// Max
	FVector4<T> Max = FVector4<T>::Max(v1i, v2i);
	if (Max.x != T(10) || Max.y != T(15) || Max.z != T(0) || Max.w != T(20))
		return __LINE__;

	// Clamp
	FVector4<T> v3i(T(5), T(15), T(-5), T(20));
	FVector4<T> MinBounds(T(0), T(0), T(0), T(0));
	FVector4<T> MaxBounds(T(10), T(10), T(10), T(10));
	FVector4<T> Clamped = FVector4<T>::Clamp(v3i, MinBounds, MaxBounds);
	if (Clamped.x != T(5) || Clamped.y != T(10) || Clamped.z != T(0) || Clamped.w != T(10))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Test registration functions
// ----------------------------------------------------------------

static int FUnitTest_FVector2_float32()
{
	return TestFVector2<float32>();
}
F_UNITTEST_REGISTER("FVector2", "float32", FUnitTest_FVector2_float32);

static int FUnitTest_FVector2_float64()
{
	return TestFVector2<float64>();
}
F_UNITTEST_REGISTER("FVector2", "float64", FUnitTest_FVector2_float64);

static int FUnitTest_FVector2_int32()
{
	return TestFVector2<int32>();
}
F_UNITTEST_REGISTER("FVector2", "int32", FUnitTest_FVector2_int32);

static int FUnitTest_FVector2_int64()
{
	return TestFVector2<int64>();
}
F_UNITTEST_REGISTER("FVector2", "int64", FUnitTest_FVector2_int64);

static int FUnitTest_FVector3_float32()
{
	return TestFVector3<float32>();
}
F_UNITTEST_REGISTER("FVector3", "float32", FUnitTest_FVector3_float32);

static int FUnitTest_FVector3_float64()
{
	return TestFVector3<float64>();
}
F_UNITTEST_REGISTER("FVector3", "float64", FUnitTest_FVector3_float64);

static int FUnitTest_FVector3_int32()
{
	return TestFVector3<int32>();
}
F_UNITTEST_REGISTER("FVector3", "int32", FUnitTest_FVector3_int32);

static int FUnitTest_FVector3_int64()
{
	return TestFVector3<int64>();
}
F_UNITTEST_REGISTER("FVector3", "int64", FUnitTest_FVector3_int64);

static int FUnitTest_FVector4_float32()
{
	return TestFVector4<float32>();
}
F_UNITTEST_REGISTER("FVector4", "float32", FUnitTest_FVector4_float32);

static int FUnitTest_FVector4_float64()
{
	return TestFVector4<float64>();
}
F_UNITTEST_REGISTER("FVector4", "float64", FUnitTest_FVector4_float64);

static int FUnitTest_FVector4_int32()
{
	return TestFVector4<int32>();
}
F_UNITTEST_REGISTER("FVector4", "int32", FUnitTest_FVector4_int32);

static int FUnitTest_FVector4_int64()
{
	return TestFVector4<int64>();
}
F_UNITTEST_REGISTER("FVector4", "int64", FUnitTest_FVector4_int64);
