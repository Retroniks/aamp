// ----------------------------------------------------------------
// File: unittest_v128.inl
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/base/cpu/v128util.h>
#include <framework/base/math/vec4.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	IsEqual
// Description:	N/A
// ----------------------------------------------------------------
F_NOINLINE static bool IsEqual(v128 a, vec4 b)
{
	const float32 Epsilon = FNumericLimits<float32>::GetEpsilonNormal();

	if (FMath::Abs(v128::Extract<0>(a) - b.x) > Epsilon)
		return false;
	if (FMath::Abs(v128::Extract<1>(a) - b.y) > Epsilon)
		return false;
	if (FMath::Abs(v128::Extract<2>(a) - b.z) > Epsilon)
		return false;
	if (FMath::Abs(v128::Extract<3>(a) - b.w) > Epsilon)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	IsEqual
// Description:	N/A
// ----------------------------------------------------------------
F_NOINLINE static bool IsEqual(v128 a, ivec4 b)
{
	if (v128::Extract_i32<0>(a) != b.x)
		return false;
	if (v128::Extract_i32<1>(a) != b.y)
		return false;
	if (v128::Extract_i32<2>(a) != b.z)
		return false;
	if (v128::Extract_i32<3>(a) != b.w)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	UnitTest_v128
// Description:	N/A
// ----------------------------------------------------------------
F_NOINLINE static int UnitTest_v128()
{
	const v128 Epsilon = v128::Scalar(FNumericLimits<float32>::GetEpsilonNormal());
	const v128 Const0 = v128::Load(0.5f, 0.0f, 0.5f, 0.0f);
	const v128 Const1 = v128::Load(0.0f, 0.5f, 0.0f, 0.5f);
	const v128 Const2 = v128::Load(0.2f, 0.4f, 0.8f, 1.6f);
	const v128 Const3 = v128::Load(0.4f, 0.3f, 0.2f, 0.1f);
	alignas(16) const float32 LoadSrc[4] = { 0.0f, 1.0f, 2.0f, 3.0f };
	alignas(16) const int32 LoadSrcI[4] = { 0, 1, 2, 3 };
	const uint8 LoadSrcU8[4] = { 7, 128, 200, 255 };

	v128 Temp;
	v128 Temp2;

	// Zero, Scalar, Scalar_i32, Inf, NegInf
	Temp = v128::Zero();
	if (!IsEqual(Temp, vec4(0.0f, 0.0f, 0.0f, 0.0f)))
		return __LINE__;
	Temp = v128::Scalar(5.0f);
	if (!IsEqual(Temp, vec4(5.0f, 5.0f, 5.0f, 5.0f)))
		return __LINE__;
	Temp = v128::Scalar_i32(42);
	if (!IsEqual(Temp, ivec4(42, 42, 42, 42)))
		return __LINE__;
	Temp = v128::Inf();
	if (v128::Extract<0>(Temp) != FNumericLimits<float32>::GetInf() || v128::Extract<1>(Temp) != FNumericLimits<float32>::GetInf() || v128::Extract<2>(Temp) != FNumericLimits<float32>::GetInf() || v128::Extract<3>(Temp) != FNumericLimits<float32>::GetInf())
		return __LINE__;
	Temp = v128::NegInf();
	if (v128::Extract<0>(Temp) != FNumericLimits<float32>::GetNegInf() || v128::Extract<1>(Temp) != FNumericLimits<float32>::GetNegInf() || v128::Extract<2>(Temp) != FNumericLimits<float32>::GetNegInf() || v128::Extract<3>(Temp) != FNumericLimits<float32>::GetNegInf())
		return __LINE__;

	// Load (immediate) and Load_i32 (immediate)
	Temp = v128::Load(0.0f, 1.0f, 2.0f, 3.0f);
	if (!IsEqual(Temp, vec4(0.0f, 1.0f, 2.0f, 3.0f)))
		return __LINE__;
	Temp2 = v128::Load_i32(0, 1, 2, 3);
	if (!IsEqual(Temp2, ivec4(0, 1, 2, 3)))
		return __LINE__;

	// Load (pointer) and Load_i32 (pointer)
	Temp = v128::Load(&LoadSrc[0]);
	if (!IsEqual(Temp, vec4(0.0f, 1.0f, 2.0f, 3.0f)))
		return __LINE__;
	Temp2 = v128::Load_i32(&LoadSrcI[0]);
	if (!IsEqual(Temp2, ivec4(0, 1, 2, 3)))
		return __LINE__;

	// Load_u8_i32 / Load_u8_f32 (widening byte loads, zero-extended)
	{
		const v128 Bytes_i32 = v128::Load_u8_i32(&LoadSrcU8[0]);
		if (!IsEqual(Bytes_i32, ivec4(7, 128, 200, 255)))
			return __LINE__;
		const v128 Bytes_f32 = v128::Load_u8_f32(&LoadSrcU8[0]);
		if (!IsEqual(Bytes_f32, vec4(7.0f, 128.0f, 200.0f, 255.0f)))
			return __LINE__;
	}

	// Store
	{
		vec4 FloatVector;
		ivec4 IntVector;
		v128::Store(Temp, &FloatVector[0]);
		v128::Store_i32(Temp2, &IntVector[0]);
		if (FloatVector != vec4(0.0f, 1.0f, 2.0f, 3.0f))
			return __LINE__;
		if (IntVector != ivec4(0, 1, 2, 3))
			return __LINE__;
	}

	// Insert
	Temp = v128::Insert<0>(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), 99.0f);
	if (!IsEqual(Temp, vec4(99.0f, 2.0f, 3.0f, 4.0f)))
		return __LINE__;
	Temp = v128::Insert<1>(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), 99.0f);
	if (!IsEqual(Temp, vec4(1.0f, 99.0f, 3.0f, 4.0f)))
		return __LINE__;
	Temp = v128::Insert<2>(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), 99.0f);
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 99.0f, 4.0f)))
		return __LINE__;
	Temp = v128::Insert<3>(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), 99.0f);
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 99.0f)))
		return __LINE__;

	// Insert_i32
	Temp = v128::Insert_i32<0>(v128::Load_i32(1, 2, 3, 4), 99);
	if (!IsEqual(Temp, ivec4(99, 2, 3, 4)))
		return __LINE__;
	Temp = v128::Insert_i32<1>(v128::Load_i32(1, 2, 3, 4), 99);
	if (!IsEqual(Temp, ivec4(1, 99, 3, 4)))
		return __LINE__;
	Temp = v128::Insert_i32<2>(v128::Load_i32(1, 2, 3, 4), 99);
	if (!IsEqual(Temp, ivec4(1, 2, 99, 4)))
		return __LINE__;
	Temp = v128::Insert_i32<3>(v128::Load_i32(1, 2, 3, 4), 99);
	if (!IsEqual(Temp, ivec4(1, 2, 3, 99)))
		return __LINE__;

	// Extract
	Temp = v128::Load(0.0f, 1.0f, 2.0f, 3.0f);
	Temp2 = v128::Load_i32(0, 1, 2, 3);
	if (v128::Extract<0>(Temp) != float32(0))
		return __LINE__;
	if (v128::Extract<1>(Temp) != float32(1))
		return __LINE__;
	if (v128::Extract<2>(Temp) != float32(2))
		return __LINE__;
	if (v128::Extract<3>(Temp) != float32(3))
		return __LINE__;
	if (v128::Extract_i32<0>(Temp2) != 0)
		return __LINE__;
	if (v128::Extract_i32<1>(Temp2) != 1)
		return __LINE__;
	if (v128::Extract_i32<2>(Temp2) != 2)
		return __LINE__;
	if (v128::Extract_i32<3>(Temp2) != 3)
		return __LINE__;

	// Negate
	Temp = v128::Negate(v128::Load(1.0f, -2.0f, 3.0f, -4.0f));
	if (!IsEqual(Temp, vec4(-1.0f, 2.0f, -3.0f, 4.0f)))
		return __LINE__;
	Temp = v128::Negate<true, false, true, false>(v128::Load(1.0f, -2.0f, 3.0f, -4.0f));
	if (!IsEqual(Temp, vec4(-1.0f, -2.0f, -3.0f, -4.0f)))
		return __LINE__;
	Temp = v128::Negate<false, true, false, true>(v128::Load(1.0f, -2.0f, 3.0f, -4.0f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
		return __LINE__;
	Temp = v128::Negate_i32(v128::Load_i32(1, -2, 3, -4));
	if (!IsEqual(Temp, ivec4(-1, 2, -3, 4)))
		return __LINE__;
	Temp = v128::Negate_i32<true, false, true, false>(v128::Load_i32(1, -2, 3, -4));
	if (!IsEqual(Temp, ivec4(-1, -2, -3, -4)))
		return __LINE__;
	Temp = v128::Negate_i32<false, true, false, true>(v128::Load_i32(1, -2, 3, -4));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 4)))
		return __LINE__;

	// Add
	Temp = v128::Add(Const0, Const1);
	if (!IsEqual(Temp, vec4(0.5f, 0.5f, 0.5f, 0.5f)))
		return __LINE__;
	Temp2 = v128::Add_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(5, 15, 25, 35));
	if (!IsEqual(Temp2, ivec4(15, 35, 55, 75)))
		return __LINE__;

	// Sub
	Temp = v128::Sub(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(0.5f, 1.0f, 1.5f, 2.0f));
	if (!IsEqual(Temp, vec4(0.5f, 1.0f, 1.5f, 2.0f)))
		return __LINE__;
	Temp2 = v128::Sub_i32(v128::Load_i32(100, 200, 300, 400), v128::Load_i32(50, 75, 100, 125));
	if (!IsEqual(Temp2, ivec4(50, 125, 200, 275)))
		return __LINE__;

	// Mul
	Temp = v128::Mul(Const0, Const3);
	if (!IsEqual(Temp, vec4(0.2f, 0.0f, 0.1f, 0.0f)))
		return __LINE__;
	Temp2 = v128::Mul_i32(v128::Load_i32(2, 3, 4, 5), v128::Load_i32(10, 20, 30, 40));
	if (!IsEqual(Temp2, ivec4(20, 60, 120, 200)))
		return __LINE__;

	// Div
	Temp = v128::Div(v128::Load(4.0f, 6.0f, 8.0f, 10.0f), v128::Load(2.0f, 3.0f, 4.0f, 5.0f));
	if (!IsEqual(Temp, vec4(2.0f, 2.0f, 2.0f, 2.0f)))
		return __LINE__;

	// MulAdd
	Temp = v128::MulAdd(v128::Load(2.0f, 3.0f, 4.0f, 5.0f), v128::Load(10.0f, 20.0f, 30.0f, 40.0f), v128::Load(1.0f, 1.0f, 1.0f, 1.0f));
	if (!IsEqual(Temp, vec4(21.0f, 61.0f, 121.0f, 201.0f)))
		return __LINE__;

	// NegMulAdd
	Temp = v128::NegMulAdd(v128::Load(2.0f, 3.0f, 4.0f, 5.0f), v128::Load(10.0f, 20.0f, 30.0f, 40.0f), v128::Load(100.0f, 50.0f, 0.0f, -1.0f));
	if (!IsEqual(Temp, vec4(80.0f, -10.0f, -120.0f, -201.0f)))
		return __LINE__;

	// HAdd
	Temp = v128::HAdd(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(5.0f, 6.0f, 7.0f, 8.0f));
	if (!IsEqual(Temp, vec4(3.0f, 7.0f, 11.0f, 15.0f)))
		return __LINE__;
	Temp = v128::HAdd(v128::Load(10.0f, 20.0f, 30.0f, 40.0f), v128::Load(1.0f, 3.0f, 5.0f, 7.0f));
	if (!IsEqual(Temp, vec4(30.0f, 70.0f, 4.0f, 12.0f)))
		return __LINE__;

	// HAdd_i32
	Temp = v128::HAdd_i32(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 7, 11, 15)))
		return __LINE__;
	Temp = v128::HAdd_i32(v128::Load_i32(100, 200, 300, 400), v128::Load_i32(10, 30, 50, 70));
	if (!IsEqual(Temp, ivec4(300, 700, 40, 120)))
		return __LINE__;

	// HSum
	Temp = v128::HSum(v128::Load(1.0f, 2.0f, 3.0f, 4.0f));
	if (!IsEqual(Temp, vec4(10.0f)))
		return __LINE__;
	Temp2 = v128::HSum_i32(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp2, ivec4(10)))
		return __LINE__;

	// Dot3, Dot4
	Temp = v128::Dot3(Const2, Const3);
	if (!IsEqual(Temp, vec4(0.36f)))
		return __LINE__;
	Temp = v128::Dot4(Const2, Const3);
	if (!IsEqual(Temp, vec4(0.52f)))
		return __LINE__;

	// Rcp
	Temp = v128::Rcp(v128::Load(2.0f, 4.0f, 8.0f, 16.0f));
	if (!IsEqual(Temp, vec4(0.5f, 0.25f, 0.125f, 0.0625f)))
		return __LINE__;

	// RcpEst
	Temp = v128::RcpEst(v128::Load(2.0f, 4.0f, 8.0f, 16.0f));
	if (FMath::Abs(v128::Extract<0>(Temp) - 0.5f) > 0.01f)
		return __LINE__;
	if (FMath::Abs(v128::Extract<1>(Temp) - 0.25f) > 0.01f)
		return __LINE__;

	// Square
	Temp = v128::Square(v128::Load(4.0f, -9.0f, 16.0f, -25.0f));
	if (!IsEqual(Temp, vec4(16.0f, 81.0f, 256.0f, 625.0f)))
		return __LINE__;

	// Sqrt
	Temp = v128::Sqrt(v128::Load(4.0f, 9.0f, 16.0f, 25.0f));
	if (!IsEqual(Temp, vec4(2.0f, 3.0f, 4.0f, 5.0f)))
		return __LINE__;

	// SqrtRcp
	Temp = v128::SqrtRcp(v128::Load(4.0f, 9.0f, 16.0f, 25.0f));
	if (FMath::Abs(v128::Extract<0>(Temp) - 0.5f) > 1e-4f)
		return __LINE__;
	if (FMath::Abs(v128::Extract<1>(Temp) - 0.333333f) > 1e-4f)
		return __LINE__;

	// SqrtRcpEst
	Temp = v128::SqrtRcpEst(v128::Load(4.0f, 9.0f, 16.0f, 25.0f));
	if (FMath::Abs(v128::Extract<0>(Temp) - 0.5f) > 0.01f)
		return __LINE__;
	if (FMath::Abs(v128::Extract<1>(Temp) - 0.333333f) > 0.01f)
		return __LINE__;

	// Abs
	Temp = v128::Abs(v128::Load(-1.0f, 2.0f, -3.0f, 4.0f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
		return __LINE__;

	// Abs_i32
	Temp = v128::Abs_i32(v128::Load_i32(-1, 2, -3, 4));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 4)))
		return __LINE__;

	// Min, Max
	Temp = v128::Min(v128::Load(1.0f, -1.0f, 3.0f, 0.5f), v128::Load(0.5f, 0.0f, 2.0f, 1.0f));
	if (!IsEqual(Temp, vec4(0.5f, -1.0f, 2.0f, 0.5f)))
		return __LINE__;
	Temp = v128::Max(v128::Load(1.0f, -1.0f, 3.0f, 0.5f), v128::Load(0.5f, 0.0f, 2.0f, 1.0f));
	if (!IsEqual(Temp, vec4(1.0f, 0.0f, 3.0f, 1.0f)))
		return __LINE__;

	// Min_i32, Max_i32
	Temp = v128::Min_i32(v128::Load_i32(10, 5, 30, 15), v128::Load_i32(8, 12, 25, 20));
	if (!IsEqual(Temp, ivec4(8, 5, 25, 15)))
		return __LINE__;
	Temp = v128::Max_i32(v128::Load_i32(10, 5, 30, 15), v128::Load_i32(8, 12, 25, 20));
	if (!IsEqual(Temp, ivec4(10, 12, 30, 20)))
		return __LINE__;

	// Clamp
	Temp = v128::Clamp(v128::Load(0.3f, 5.0f, -2.0f, 1.5f), v128::Load(0.0f, 0.0f, 0.0f, 0.0f), v128::Load(1.0f, 1.0f, 1.0f, 1.0f));
	if (!IsEqual(Temp, vec4(0.3f, 1.0f, 0.0f, 1.0f)))
		return __LINE__;
	Temp = v128::Clamp(v128::Load(-1.0f, 0.5f, 2.0f, 0.0f), v128::Load(0.0f, 0.0f, 0.0f, 0.0f), v128::Load(1.0f, 1.0f, 1.0f, 1.0f));
	if (!IsEqual(Temp, vec4(0.0f, 0.5f, 1.0f, 0.0f)))
		return __LINE__;

	// Clamp_i32
	Temp = v128::Clamp_i32(v128::Load_i32(5, 15, -5, 25), v128::Load_i32(0, 0, 0, 0), v128::Load_i32(10, 10, 10, 10));
	if (!IsEqual(Temp, ivec4(5, 10, 0, 10)))
		return __LINE__;
	Temp = v128::Clamp_i32(v128::Load_i32(-10, 5, 20, 0), v128::Load_i32(0, 0, 0, 0), v128::Load_i32(15, 15, 15, 15));
	if (!IsEqual(Temp, ivec4(0, 5, 15, 0)))
		return __LINE__;

	// Floor
	Temp = v128::Floor(v128::Load(1.1f, 2.9f, -1.1f, -2.9f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, -2.0f, -3.0f)))
		return __LINE__;
	Temp = v128::Floor(v128::Load(0.5f, -0.5f, 1.99f, -1.99f));
	if (!IsEqual(Temp, vec4(0.0f, -1.0f, 1.0f, -2.0f)))
		return __LINE__;

	// Ceil
	Temp = v128::Ceil(v128::Load(1.1f, 2.9f, -1.1f, -2.9f));
	if (!IsEqual(Temp, vec4(2.0f, 3.0f, -1.0f, -2.0f)))
		return __LINE__;
	Temp = v128::Ceil(v128::Load(0.5f, -0.5f, 1.99f, -1.99f));
	if (!IsEqual(Temp, vec4(1.0f, 0.0f, 2.0f, -1.0f)))
		return __LINE__;

	// Trunc
	Temp = v128::Trunc(v128::Load(1.1f, 2.9f, -1.1f, -2.9f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, -1.0f, -2.0f)))
		return __LINE__;
	Temp = v128::Trunc(v128::Load(0.5f, -0.5f, 1.99f, -1.99f));
	if (!IsEqual(Temp, vec4(0.0f, 0.0f, 1.0f, -1.0f)))
		return __LINE__;

	// Round
	Temp = v128::Round(v128::Load(1.1f, 2.9f, -1.1f, -2.9f));
	if (!IsEqual(Temp, vec4(1.0f, 3.0f, -1.0f, -3.0f)))
		return __LINE__;
	Temp = v128::Round(v128::Load(0.5f, 1.5f, 2.5f, 3.5f));
	// Round uses banker's rounding (ties to even)
	if (!IsEqual(Temp, vec4(0.0f, 2.0f, 2.0f, 4.0f)))
		return __LINE__;
	Temp = v128::Round(v128::Load(-0.5f, -1.5f, -2.5f, -3.5f));
	if (!IsEqual(Temp, vec4(0.0f, -2.0f, -2.0f, -4.0f)))
		return __LINE__;

	// Any
	if (v128::Any(v128::Load_i32(0, 0, 0, 0)))
		return __LINE__;
	if (!v128::Any(v128::Load_i32(-1, 0, 0, 0)))
		return __LINE__;
	if (!v128::Any(v128::Load_i32(0, -1, 0, 0)))
		return __LINE__;
	if (!v128::Any(v128::Load_i32(0, 0, -1, 0)))
		return __LINE__;
	if (!v128::Any(v128::Load_i32(0, 0, 0, -1)))
		return __LINE__;
	if (!v128::Any(v128::Load_i32(-1, -1, -1, -1)))
		return __LINE__;
	if (!v128::Any(v128::CompareG(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(0.0f, 3.0f, 4.0f, 5.0f))))
		return __LINE__;
	if (v128::Any(v128::CompareG(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(2.0f, 3.0f, 4.0f, 5.0f))))
		return __LINE__;

	// All
	if (!v128::All(v128::Load_i32(-1, -1, -1, -1)))
		return __LINE__;
	if (v128::All(v128::Load_i32(0, -1, -1, -1)))
		return __LINE__;
	if (v128::All(v128::Load_i32(-1, 0, -1, -1)))
		return __LINE__;
	if (v128::All(v128::Load_i32(-1, -1, 0, -1)))
		return __LINE__;
	if (v128::All(v128::Load_i32(-1, -1, -1, 0)))
		return __LINE__;
	if (v128::All(v128::Load_i32(0, 0, 0, 0)))
		return __LINE__;
	if (!v128::All(v128::CompareG(v128::Load(5.0f, 6.0f, 7.0f, 8.0f), v128::Load(1.0f, 2.0f, 3.0f, 4.0f))))
		return __LINE__;
	if (v128::All(v128::CompareG(v128::Load(5.0f, 6.0f, 7.0f, 8.0f), v128::Load(1.0f, 2.0f, 3.0f, 9.0f))))
		return __LINE__;

	// Compare
	Temp = v128::CompareEQ(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, 0, -1, 0)))
		return __LINE__;
	Temp = v128::CompareEQ_i32(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(1, 5, 3, 8));
	if (!IsEqual(Temp, ivec4(-1, 0, -1, 0)))
		return __LINE__;
	Temp = v128::CompareNEQ(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, -1, 0, -1)))
		return __LINE__;
	Temp = v128::CompareNEQ_i32(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(1, 5, 3, 8));
	if (!IsEqual(Temp, ivec4(0, -1, 0, -1)))
		return __LINE__;
	Temp = v128::CompareGE(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, -1, -1, 0)))
		return __LINE__;
	Temp = v128::CompareGE_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(0, -1, -1, 0)))
		return __LINE__;
	Temp = v128::CompareG(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, -1, 0, 0)))
		return __LINE__;
	Temp = v128::CompareG_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(0, 0, -1, 0)))
		return __LINE__;
	Temp = v128::CompareLE(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, 0, -1, -1)))
		return __LINE__;
	Temp = v128::CompareLE_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(-1, -1, 0, -1)))
		return __LINE__;
	Temp = v128::CompareL(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, 0, 0, -1)))
		return __LINE__;
	Temp = v128::CompareL_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(-1, 0, 0, -1)))
		return __LINE__;

	// Shuffle1
	Temp = v128::Shuffle1<2, 0, 3, 1>(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(3, 1, 4, 2)))
		return __LINE__;

	// Shuffle2
	Temp = v128::Shuffle2<0, 1, 2, 3>(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 7, 8)))
		return __LINE__;
	Temp = v128::Shuffle2<3, 2, 1, 0>(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(4, 3, 6, 5)))
		return __LINE__;
	Temp = v128::Shuffle2<0, 0, 0, 0>(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 1, 5, 5)))
		return __LINE__;

	// Rotate
	Temp = v128::RotateR(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(4, 1, 2, 3)))
		return __LINE__;
	Temp = v128::RotateR2(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(3, 4, 1, 2)))
		return __LINE__;
	Temp = v128::RotateL(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(2, 3, 4, 1)))
		return __LINE__;
	Temp = v128::RotateL2(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(3, 4, 1, 2)))
		return __LINE__;

	// Splat
	Temp = v128::Load_i32(1, 2, 3, 4);
	if (!IsEqual(v128::Splat<0>(Temp), ivec4(1)))
		return __LINE__;
	if (!IsEqual(v128::Splat<1>(Temp), ivec4(2)))
		return __LINE__;
	if (!IsEqual(v128::Splat<2>(Temp), ivec4(3)))
		return __LINE__;
	if (!IsEqual(v128::Splat<3>(Temp), ivec4(4)))
		return __LINE__;

	// Dup
	Temp = v128::DupLow(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(1, 1, 3, 3)))
		return __LINE__;
	Temp = v128::DupHigh(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(2, 2, 4, 4)))
		return __LINE__;

	// Concat
	Temp = v128::ConcatLow(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 5, 6)))
		return __LINE__;
	Temp = v128::ConcatHigh(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 4, 7, 8)))
		return __LINE__;

	// Interleave
	Temp = v128::InterleaveLow(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 5, 2, 6)))
		return __LINE__;
	Temp = v128::InterleaveHigh(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 7, 4, 8)))
		return __LINE__;

	// Not, And, Or
	Temp = v128::Not(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(~1, ~2, ~3, ~4)))
		return __LINE__;
	Temp = v128::And(v128::Load_i32(255, 255, 255, 255), v128::Load_i32(32, 64, 128, 256));
	if (!IsEqual(Temp, ivec4(32, 64, 128, 0)))
		return __LINE__;
	Temp = v128::Or(v128::Load_i32(1, 1, 1, 1), v128::Load_i32(32, 64, 128, 256));
	if (!IsEqual(Temp, ivec4(33, 65, 129, 257)))
		return __LINE__;

	// ShiftLeftByte (byte-shift semantics; should carry across 32-bit lanes)
	Temp = v128::ShiftLeftByte<1>(v128::Load_i32(0x03020100, 0x07060504, 0x0B0A0908, 0x0F0E0D0C));
	if (!IsEqual(Temp, ivec4(0x02010000, 0x06050403, 0x0A090807, 0x0E0D0C0B)))
		return __LINE__;

	// ShiftLeft_i32
	Temp = v128::ShiftLeft_i32<1>(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(2, 4, 6, 8)))
		return __LINE__;
	Temp = v128::ShiftLeft_i32<4>(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(16, 32, 48, 64)))
		return __LINE__;
	Temp = v128::ShiftLeft_i32<23>(v128::Load_i32(0, 1, 127, 255));
	if (!IsEqual(Temp, ivec4(0, 1 << 23, 127 << 23, 255 << 23)))
		return __LINE__;

	// ShiftRight_i32 (logical / unsigned)
	Temp = v128::ShiftRight_i32<1>(v128::Load_i32(2, 4, 6, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 4)))
		return __LINE__;
	Temp = v128::ShiftRight_i32<4>(v128::Load_i32(16, 32, 48, 64));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 4)))
		return __LINE__;
	Temp = v128::ShiftRight_i32<23>(v128::Load_i32(1 << 23, 127 << 23, 255 << 23, 0));
	if (!IsEqual(Temp, ivec4(1, 127, 255, 0)))
		return __LINE__;
	// Logical (unsigned) shift: high bit should not sign-extend
	Temp = v128::ShiftRight_i32<1>(v128::Load_i32(-1, -2, int32(0x80000000u), int32(0xFFFFFFFFu)));
	if (!IsEqual(Temp, ivec4(int32(0x7FFFFFFFu), int32(0x7FFFFFFFu), int32(0x40000000), int32(0x7FFFFFFFu))))
		return __LINE__;

	// Select (runtime mask)
	Temp = v128::Select(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(10.0f, 20.0f, 30.0f, 40.0f), v128::Load_i32(0, -1, 0, -1));
	if (!IsEqual(Temp, vec4(1.0f, 20.0f, 3.0f, 40.0f)))
		return __LINE__;
	Temp = v128::Select(v128::Load(5.0f, 6.0f, 7.0f, 8.0f), v128::Load(50.0f, 60.0f, 70.0f, 80.0f), v128::Load_i32(-1, -1, 0, 0));
	if (!IsEqual(Temp, vec4(50.0f, 60.0f, 7.0f, 8.0f)))
		return __LINE__;

	// Select (compile-time mask)
	Temp = v128::Select<1,0,1,0>(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(5, 2, 7, 4)))
		return __LINE__;

	// ReplaceW
	Temp = v128::ReplaceW(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 8)))
		return __LINE__;

	// Pack
	if (v128::Pack_int8(v128::Load(7.0f, -1.0f, 256.0f, -256.0f)) != 0x807FFF07)
		return __LINE__;
	if (v128::Pack_uint8(v128::Load(7.0f, -1.0f, 256.0f, -256.0f)) != 0xFF0007)
		return __LINE__;
	if (v128::Pack_uint8(v128::Load(-1.5f, 1.5f, -2.5f, -2.5f)) != 0x100)
		return __LINE__;

	// Conv
	Temp = v128::Cast_i32(v128::Load(-1.1f, 1.1f, -1.9f, 1.9f));
	if (!IsEqual(Temp, ivec4(-1, 1, -1, 1)))
		return __LINE__;
	Temp = v128::Cast_i32(v128::Load(-1.5f, 1.5f, -2.5f, 2.5f));
	if (!IsEqual(Temp, ivec4(-1, 1, -2, 2)))
		return __LINE__;
	Temp = v128::Cast_f32(v128::Load_i32(1, -2, 3, -4));
	if (!IsEqual(Temp, vec4(1.0f, -2.0f, 3.0f, -4.0f)))
		return __LINE__;

	// v128Util

	// HSum3
	Temp = v128Util::HSum3(v128::Load(1.0f, 2.0f, 3.0f, 100.0f));
	if (!IsEqual(Temp, vec4(6.0f)))
		return __LINE__;

	// Normalize
	{
		const float32 Len = FMath::Sqrt(1.0f + 4.0f + 4.0f + 4.0f);
		Temp = v128Util::Normalize(v128::Load(1.0f, 2.0f, 2.0f, 2.0f));
		if (!IsEqual(Temp, vec4(1.0f / Len, 2.0f / Len, 2.0f / Len, 2.0f / Len)))
			return __LINE__;
	}

	// Normalize3
	Temp = v128Util::Normalize3(v128::Load(3.0f, 0.0f, 4.0f, 99.0f));
	if (!IsEqual(Temp, vec4(0.6f, 0.0f, 0.8f, 99.0f)))
		return __LINE__;

	// NormalizeW
	Temp = v128Util::NormalizeW(v128::Load(2.0f, 4.0f, 6.0f, 2.0f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 1.0f)))
		return __LINE__;

	// Cross3
	Temp = v128Util::Cross3(v128::Load(1.0f, 0.0f, 0.0f, 8.0f), v128::Load(0.0f, 1.0f, 0.0f, 4.0f));
	if (!IsEqual(Temp, vec4(0.0f, 0.0f, 1.0f, 0.0f)))
		return __LINE__;
	Temp = v128Util::Cross3(v128::Load(1.0f, 2.0f, 3.0f, -1.0f), v128::Load(4.0f, 5.0f, 6.0f, 2.0f));
	if (!IsEqual(Temp, vec4(-3.0f, 6.0f, -3.0f, 0.0f)))
		return __LINE__;

	// ExpEst
	{
		const float32 Tol = 1e-3f;

		// exp(0) = 1
		Temp = v128Util::ExpEst(v128::Zero());
		if (FMath::Abs(v128::Extract<0>(Temp) - 1.0f) > Tol)
			return __LINE__;

		// exp(1) = e
		Temp = v128Util::ExpEst(v128::Scalar(1.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 2.71828182845f) > Tol)
			return __LINE__;

		// exp(-1) = 1/e
		Temp = v128Util::ExpEst(v128::Scalar(-1.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 0.36787944117f) > Tol)
			return __LINE__;

		// Four different values
		Temp = v128Util::ExpEst(v128::Load(0.0f, 1.0f, -1.0f, 2.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 1.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<1>(Temp) - 2.71828182845f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<2>(Temp) - 0.36787944117f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<3>(Temp) - 7.38905609893f) > Tol)
			return __LINE__;

		// Clamping: large positive
		Temp = v128Util::ExpEst(v128::Scalar(100.0f));
		if (v128::Extract<0>(Temp) < 1e30f)
			return __LINE__;

		// Clamping: large negative -> near zero
		Temp = v128Util::ExpEst(v128::Scalar(-100.0f));
		if (v128::Extract<0>(Temp) > 1e-30f)
			return __LINE__;
	}

	// LogEst
	{
		const float32 Tol = 1e-3f;

		// log(1) = 0
		Temp = v128Util::LogEst(v128::Scalar(1.0f));
		if (FMath::Abs(v128::Extract<0>(Temp)) > Tol)
			return __LINE__;

		// log(e) = 1
		Temp = v128Util::LogEst(v128::Scalar(2.71828182845f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 1.0f) > Tol)
			return __LINE__;

		// log(0.5)
		Temp = v128Util::LogEst(v128::Scalar(0.5f));
		if (FMath::Abs(v128::Extract<0>(Temp) - (-0.69314718056f)) > Tol)
			return __LINE__;

		// Four different values
		Temp = v128Util::LogEst(v128::Load(1.0f, 2.71828182845f, 10.0f, 0.1f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 0.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<1>(Temp) - 1.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<2>(Temp) - 2.30258509299f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<3>(Temp) - (-2.30258509299f)) > Tol)
			return __LINE__;
	}

	// Exp2Est
	{
		const float32 Tol = 1e-4f;

		// 2^0 = 1
		Temp = v128Util::Exp2Est(v128::Zero());
		if (FMath::Abs(v128::Extract<0>(Temp) - 1.0f) > Tol)
			return __LINE__;

		// 2^1 = 2
		Temp = v128Util::Exp2Est(v128::Scalar(1.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 2.0f) > Tol)
			return __LINE__;

		// 2^10 = 1024
		Temp = v128Util::Exp2Est(v128::Scalar(10.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 1024.0f) > 0.1f)
			return __LINE__;

		// Four different values
		Temp = v128Util::Exp2Est(v128::Load(0.0f, 1.0f, -1.0f, 3.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 1.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<1>(Temp) - 2.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<2>(Temp) - 0.5f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<3>(Temp) - 8.0f) > Tol)
			return __LINE__;
	}

	// Log2Est
	{
		const float32 Tol = 1e-4f;

		// log2(1) = 0
		Temp = v128Util::Log2Est(v128::Scalar(1.0f));
		if (FMath::Abs(v128::Extract<0>(Temp)) > Tol)
			return __LINE__;

		// log2(2) = 1
		Temp = v128Util::Log2Est(v128::Scalar(2.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 1.0f) > Tol)
			return __LINE__;

		// log2(1024) = 10
		Temp = v128Util::Log2Est(v128::Scalar(1024.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 10.0f) > Tol)
			return __LINE__;

		// Four different values
		Temp = v128Util::Log2Est(v128::Load(1.0f, 2.0f, 4.0f, 8.0f));
		if (FMath::Abs(v128::Extract<0>(Temp) - 0.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<1>(Temp) - 1.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<2>(Temp) - 2.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<3>(Temp) - 3.0f) > Tol)
			return __LINE__;
	}

	// Roundtrip: exp(log(x)) ~ x
	{
		const float32 Tol = 1e-3f;
		Temp = v128Util::ExpEst(v128Util::LogEst(v128::Load(0.5f, 1.0f, 5.0f, 100.0f)));
		if (FMath::Abs(v128::Extract<0>(Temp) - 0.5f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<1>(Temp) - 1.0f) > Tol)
			return __LINE__;
		if (FMath::Abs(v128::Extract<2>(Temp) - 5.0f) > Tol * 5.0f)
			return __LINE__;
		if (FMath::Abs(v128::Extract<3>(Temp) - 100.0f) > Tol * 100.0f)
			return __LINE__;
	}

	// Transpose (4x4 matrix transpose)
	{
		const v128 m0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 m1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 m2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 m3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		v128 t0, t1, t2, t3;

		v128Util::Transpose(m0, m1, m2, m3, t0, t1, t2, t3);
		if (!IsEqual(t0, vec4(1.0f, 5.0f, 9.0f, 13.0f)))
			return __LINE__;
		if (!IsEqual(t1, vec4(2.0f, 6.0f, 10.0f, 14.0f)))
			return __LINE__;
		if (!IsEqual(t2, vec4(3.0f, 7.0f, 11.0f, 15.0f)))
			return __LINE__;
		if (!IsEqual(t3, vec4(4.0f, 8.0f, 12.0f, 16.0f)))
			return __LINE__;
	}

	// Transpose (in-place)
	{
		v128 m0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		v128 m1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		v128 m2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		v128 m3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);

		v128Util::Transpose(m0, m1, m2, m3);
		if (!IsEqual(m0, vec4(1.0f, 5.0f, 9.0f, 13.0f)))
			return __LINE__;
		if (!IsEqual(m1, vec4(2.0f, 6.0f, 10.0f, 14.0f)))
			return __LINE__;
		if (!IsEqual(m2, vec4(3.0f, 7.0f, 11.0f, 15.0f)))
			return __LINE__;
		if (!IsEqual(m3, vec4(4.0f, 8.0f, 12.0f, 16.0f)))
			return __LINE__;
	}

	// Transpose3x3 (output version)
	{
		const v128 m0 = v128::Load(1.0f, 2.0f, 3.0f, 999.0f);
		const v128 m1 = v128::Load(4.0f, 5.0f, 6.0f, 888.0f);
		const v128 m2 = v128::Load(7.0f, 8.0f, 9.0f, 777.0f);
		v128 r0, r1, r2;

		v128Util::Transpose3x3(m0, m1, m2, r0, r1, r2);
		if (!IsEqual(r0, vec4(1.0f, 4.0f, 7.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(2.0f, 5.0f, 8.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(3.0f, 6.0f, 9.0f, 0.0f)))
			return __LINE__;
	}

	// Transpose3x3 (in-place)
	{
		v128 m0 = v128::Load(1.0f, 2.0f, 3.0f, 999.0f);
		v128 m1 = v128::Load(4.0f, 5.0f, 6.0f, 888.0f);
		v128 m2 = v128::Load(7.0f, 8.0f, 9.0f, 777.0f);

		v128Util::Transpose3x3(m0, m1, m2);
		if (!IsEqual(m0, vec4(1.0f, 4.0f, 7.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(m1, vec4(2.0f, 5.0f, 8.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(m2, vec4(3.0f, 6.0f, 9.0f, 0.0f)))
			return __LINE__;
	}

	// v128Util::ColumnMajor::MatrixDeterminant

	// MatrixDeterminant - Identity matrix
	{
		const v128 id0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 id1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 id2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 id3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);

		const v128 Det = v128Util::ColumnMajor::MatrixDeterminant(id0, id1, id2, id3);
		if (FMath::Abs(v128::Extract<0>(Det) - 1.0f) > 1e-4f)
			return __LINE__;
	}

	// MatrixDeterminant - Scale matrix
	{
		const v128 sc0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 sc1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 sc2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 sc3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);

		const v128 Det = v128Util::ColumnMajor::MatrixDeterminant(sc0, sc1, sc2, sc3);
		if (FMath::Abs(v128::Extract<0>(Det) - 24.0f) > 1e-4f) // 2*3*4*1 = 24
			return __LINE__;
	}

	// MatrixDeterminant - Known test matrix
	{
		const v128 m0 = v128::Load(1.0f, 0.0f, 2.0f, -1.0f);
		const v128 m1 = v128::Load(3.0f, 0.0f, 0.0f, 5.0f);
		const v128 m2 = v128::Load(2.0f, 1.0f, 4.0f, -3.0f);
		const v128 m3 = v128::Load(1.0f, 0.0f, 5.0f, 0.0f);

		const v128 Det = v128Util::ColumnMajor::MatrixDeterminant(m0, m1, m2, m3);
		if (FMath::Abs(v128::Extract<0>(Det) - 30.0f) > 1e-4f)
			return __LINE__;
	}

	// v128Util::ColumnMajor::MatrixInverse

	// MatrixInverse - Identity matrix
	{
		const v128 Id0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 Id1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 Id2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 Id3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128Util::ColumnMajor::MatrixInverse(Id0, Id1, Id2, Id3, Inv0, Inv1, Inv2, Inv3, Epsilon);
		if (!bResult)
			return __LINE__;
		if (!IsEqual(Inv0, vec4(1.0f, 0.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(Inv1, vec4(0.0f, 1.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(Inv2, vec4(0.0f, 0.0f, 1.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(Inv3, vec4(0.0f, 0.0f, 0.0f, 1.0f)))
			return __LINE__;
	}

	// MatrixInverse - Scale matrix
	{
		const v128 Sc0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 Sc1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 Sc2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 Sc3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128Util::ColumnMajor::MatrixInverse(Sc0, Sc1, Sc2, Sc3, Inv0, Inv1, Inv2, Inv3, Epsilon);
		if (!bResult)
			return __LINE__;
		if (!IsEqual(Inv0, vec4(0.5f, 0.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(Inv1, vec4(0.0f, 0.333333f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(Inv2, vec4(0.0f, 0.0f, 0.25f, 0.0f)))
			return __LINE__;
		if (!IsEqual(Inv3, vec4(0.0f, 0.0f, 0.0f, 1.0f)))
			return __LINE__;
	}

	// MatrixInverse - Verify M * M^-1 = I
	{
		const v128 M0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 M1 = v128::Load(0.0f, 2.0f, 0.0f, 0.0f);
		const v128 M2 = v128::Load(0.0f, 0.0f, 3.0f, 0.0f);
		const v128 M3 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128Util::ColumnMajor::MatrixInverse(M0, M1, M2, M3, Inv0, Inv1, Inv2, Inv3, Epsilon);
		if (!bResult)
			return __LINE__;

		// Multiply original by inverse to get identity
		v128 R0, R1, R2, R3;
		v128Util::ColumnMajor::MatrixMultiply(M0, M1, M2, M3, Inv0, Inv1, Inv2, Inv3, R0, R1, R2, R3);

		// Check if result is close to identity
		if (FMath::Abs(v128::Extract<0>(R0) - 1.0f) > 1e-4f)
			return __LINE__;
		if (FMath::Abs(v128::Extract<1>(R1) - 1.0f) > 1e-4f)
			return __LINE__;
		if (FMath::Abs(v128::Extract<2>(R2) - 1.0f) > 1e-4f)
			return __LINE__;
		if (FMath::Abs(v128::Extract<3>(R3) - 1.0f) > 1e-4f)
			return __LINE__;
		// Check off-diagonal elements are near zero
		if (FMath::Abs(v128::Extract<1>(R0)) > 1e-4f || FMath::Abs(v128::Extract<2>(R0)) > 1e-4f)
			return __LINE__;
	}

	// MatrixInverse - Singular matrix (should fail)
	{
		const v128 Z0 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		const v128 Z1 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		const v128 Z2 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		const v128 Z3 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128Util::ColumnMajor::MatrixInverse(Z0, Z1, Z2, Z3, Inv0, Inv1, Inv2, Inv3, Epsilon);
		if (bResult) // Should return false for zero matrix
			return __LINE__;
	}

	// v128Util::ColumnMajor

	// ColumnMajor::Transform - Identity matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 col3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform - Scale matrix
	{
		const v128 col0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 col3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(2.0f, 6.0f, 12.0f, 4.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform - Translation matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 col3 = v128::Load(5.0f, 6.0f, 7.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 1.0f);

		Temp = v128Util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(6.0f, 8.0f, 10.0f, 1.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform - General matrix
	{
		const v128 col0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 col1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 col2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 col3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(90.0f, 100.0f, 110.0f, 120.0f)))
			return __LINE__;
	}

	// ColumnMajor::TransformTransposed - Identity matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 col3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::TransformTransposed(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// ColumnMajor::TransformTransposed - General matrix
	{
		const v128 col0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 col1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 col2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 col3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::TransformTransposed(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(30.0f, 70.0f, 110.0f, 150.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform3x3 - Identity matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::Transform3x3(col0, col1, col2, v);
		// Only first 3 components of vector are transformed
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform3x3 - Scale matrix
	{
		const v128 col0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 999.0f);

		Temp = v128Util::ColumnMajor::Transform3x3(col0, col1, col2, v);
		if (!IsEqual(Temp, vec4(2.0f, 6.0f, 12.0f, 999.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform3x3 - Rotation matrix
	{
		const v128 col0 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(-1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 v = v128::Load(1.0f, 0.0f, 0.0f, 5.0f);

		Temp = v128Util::ColumnMajor::Transform3x3(col0, col1, col2, v);
		if (!IsEqual(Temp, vec4(0.0f, 1.0f, 0.0f, 5.0f)))
			return __LINE__;
	}

	// ColumnMajor::TransformTransposed3x3 - Identity matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128Util::ColumnMajor::TransformTransposed3x3(col0, col1, col2, v);
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// ColumnMajor::TransformTransposed3x3 - General matrix
	{
		const v128 col0 = v128::Load(1.0f, 2.0f, 3.0f, 0.0f);
		const v128 col1 = v128::Load(4.0f, 5.0f, 6.0f, 0.0f);
		const v128 col2 = v128::Load(7.0f, 8.0f, 9.0f, 0.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 999.0f);

		Temp = v128Util::ColumnMajor::TransformTransposed3x3(col0, col1, col2, v);
		if (!IsEqual(Temp, vec4(14.0f, 32.0f, 50.0f, 999.0f)))
			return __LINE__;
	}

	return 0;
}
