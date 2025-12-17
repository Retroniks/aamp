// ----------------------------------------------------------------
// File: unittest_v128.inl
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/base/cpu/v128util.h>
#include <framework/base/math/vec4.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Function:	IsEqual
// Description: N/A
// ----------------------------------------------------------------
F_NOINLINE static bool IsEqual(v128 a, vec4 b)
{
	const fp32 EqualEpsilon = 1e-4f;

	if (FMath::Abs(v128::Extract(a, 0) - b.x) > EqualEpsilon)
		return false;
	if (FMath::Abs(v128::Extract(a, 1) - b.y) > EqualEpsilon)
		return false;
	if (FMath::Abs(v128::Extract(a, 2) - b.z) > EqualEpsilon)
		return false;
	if (FMath::Abs(v128::Extract(a, 3) - b.w) > EqualEpsilon)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	IsEqual
// Description: N/A
// ----------------------------------------------------------------
F_NOINLINE static bool IsEqual(v128 a, ivec4 b)
{
	if (v128::Extract_i32(a, 0) != b.x)
		return false;
	if (v128::Extract_i32(a, 1) != b.y)
		return false;
	if (v128::Extract_i32(a, 2) != b.z)
		return false;
	if (v128::Extract_i32(a, 3) != b.w)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	UnitTest_v128
// Description: N/A
// ----------------------------------------------------------------
F_NOINLINE static int UnitTest_v128()
{
	const v128 Const0 = v128::Load(0.5f, 0.0f, 0.5f, 0.0f);
	const v128 Const1 = v128::Load(0.0f, 0.5f, 0.0f, 0.5f);
	const v128 Const2 = v128::Load(0.2f, 0.4f, 0.8f, 1.6f);
	const v128 Const3 = v128::Load(0.4f, 0.3f, 0.2f, 0.1f);
	const v128 Const4 = v128::Load(0.1f, 0.3f, 0.2f, 0.4f);

	v128 Temp;
	v128 Temp2;

	// Add, Sub, Mul, Div
	Temp = v128::Sub(v128::Add(Const0, Const1), Const2);
	Temp = v128::Div(v128::Mul(Temp, Const3), Const4);
	if (!IsEqual(Temp, vec4(1.2f, 0.1f, -0.3f, -0.275f)))
		return __LINE__;

	// Rcp, MAdd
	Temp = v128::Rcp(Temp);
	Temp = v128::MulAdd(Temp, Const0, Const1);
	if (!IsEqual(Temp, vec4(0.41666666666f, 0.5f, -1.6666666666f, 0.5f)))
		return __LINE__;

	// Min, Max
	Temp = v128::Min(Temp, Const4);
	Temp = v128::Max(Temp, Const0);
	if (!IsEqual(Temp, vec4(0.5f, 0.3f, 0.5f, 0.4f)))
		return __LINE__;

	// Dot3, Dot4
	Temp = v128::Dot3(Const2, Const3);
	if (!IsEqual(Temp, vec4(0.36f)))
		return __LINE__;
	Temp = v128::Dot4(Const2, Const3);
	if (!IsEqual(Temp, vec4(0.52f)))
		return __LINE__;

	// Compare
	Temp = v128::CompareGE(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, -1, -1, 0)))
		return __LINE__;
	Temp = v128::CompareG(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, -1, 0, 0)))
		return __LINE__;
	Temp = v128::CompareLE(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, 0, -1, -1)))
		return __LINE__;
	Temp = v128::CompareL(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, 0, 0, -1)))
		return __LINE__;
	Temp = v128::CompareEQ(v128::Load(1.0f, 2.0f, 3.0f, 4.0f), v128::Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, 0, -1, 0)))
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
	if (!IsEqual(v128::Splat(Temp, 0), ivec4(1)))
		return __LINE__;
	if (!IsEqual(v128::Splat(Temp, 1), ivec4(2)))
		return __LINE__;
	if (!IsEqual(v128::Splat(Temp, 2), ivec4(3)))
		return __LINE__;
	if (!IsEqual(v128::Splat(Temp, 3), ivec4(4)))
		return __LINE__;

	// Mux
	Temp = v128::MuxLow(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 5, 6)))
		return __LINE__;
	Temp = v128::MuxHigh(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 4, 7, 8)))
		return __LINE__;

	// Merge
	Temp = v128::MergeLow(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 5, 2, 6)))
		return __LINE__;
	Temp = v128::MergeHigh(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 7, 4, 8)))
		return __LINE__;

	// Shuffle
	Temp = v128::Shuffle1(v128::Load_i32(1, 2, 3, 4), 2, 0, 3, 1);
	if (!IsEqual(Temp, ivec4(3, 1, 4, 2)))
		return __LINE__;

	// And, Or, Not
	Temp = v128::And(v128::Load_i32(255, 255, 255, 255), v128::Load_i32(32, 64, 128, 256));
	if (!IsEqual(Temp, ivec4(32, 64, 128, 0)))
		return __LINE__;
	Temp = v128::Or(v128::Load_i32(1, 1, 1, 1), v128::Load_i32(32, 64, 128, 256));
	if (!IsEqual(Temp, ivec4(33, 65, 129, 257)))
		return __LINE__;
	Temp = v128::Not(v128::Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(~1, ~2, ~3, ~4)))
		return __LINE__;

	// ShiftLeftByte
	Temp = v128::ShiftLeftByte(v128::Load_i32(1, 2, 3, 4), 1);
	if (!IsEqual(Temp, ivec4(256, 512, 768, 1024)))
		return __LINE__;

	// Blend
	Temp = v128::Blend(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8), v128::Load_i32(0, ~0, 0, ~0));
	if (!IsEqual(Temp, ivec4(5, 2, 7, 4)))
		return __LINE__;

	// ReplaceW
	Temp = v128::ReplaceW(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 8)))
		return __LINE__;

	// Extract
	Temp = v128::Load(0.0f, 1.0f, 2.0f, 3.0f);
	Temp2 = v128::Load_i32(0, 1, 2, 3);
	for (uint8 i = 0; i < 4; i++)
	{
		if (v128::Extract(Temp, i) != fp32(i))
			return __LINE__;
		if (v128::Extract_i32(Temp2, i) != i)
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

	// Pack
	if (v128::Pack_uint8(v128::Load(7.0f, -1.0f, 256.0f, -256.0f)) != 0xFF0007)
		return __LINE__;
	if (v128::Pack_int8(v128::Load(7.0f, -1.0f, 256.0f, -256.0f)) != 0x807FFF07)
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

	// Integer arithmetic (Add_i32, Sub_i32, Mul_i32)
	Temp = v128::Add_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(5, 15, 25, 35));
	if (!IsEqual(Temp, ivec4(15, 35, 55, 75)))
		return __LINE__;
	Temp = v128::Sub_i32(v128::Load_i32(100, 200, 300, 400), v128::Load_i32(50, 75, 100, 125));
	if (!IsEqual(Temp, ivec4(50, 125, 200, 275)))
		return __LINE__;
	Temp = v128::Mul_i32(v128::Load_i32(2, 3, 4, 5), v128::Load_i32(10, 20, 30, 40));
	if (!IsEqual(Temp, ivec4(20, 60, 120, 200)))
		return __LINE__;

	// RcpEst
	Temp = v128::RcpEst(v128::Load(2.0f, 4.0f, 8.0f, 16.0f));
	// Reciprocal estimate may not be exact, check with larger epsilon
	if (FMath::Abs(v128::Extract(Temp, 0) - 0.5f) > 0.01f)
		return __LINE__;
	if (FMath::Abs(v128::Extract(Temp, 1) - 0.25f) > 0.01f)
		return __LINE__;

	// Sqrt
	Temp = v128::Sqrt(v128::Load(4.0f, 9.0f, 16.0f, 25.0f));
	if (!IsEqual(Temp, vec4(2.0f, 3.0f, 4.0f, 5.0f)))
		return __LINE__;

	// RSqrtEst (estimate may not be exact, check with larger epsilon)
	Temp = v128::RcpSqrtEst(v128::Load(4.0f, 9.0f, 16.0f, 25.0f));
	if (FMath::Abs(v128::Extract(Temp, 0) - 0.5f) > 0.01f)
		return __LINE__;
	if (FMath::Abs(v128::Extract(Temp, 1) - 0.333333f) > 0.01f)
		return __LINE__;

	// Abs
	Temp = v128::Abs(v128::Load(-1.0f, 2.0f, -3.0f, 4.0f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
		return __LINE__;

	// Constants (v128_Zero, v128_Inf, v128_NegInf)
	Temp = v128::Zero();
	if (!IsEqual(Temp, vec4(0.0f, 0.0f, 0.0f, 0.0f)))
		return __LINE__;

	// Scalar loads
	Temp = v128::Scalar(5.0f);
	if (!IsEqual(Temp, vec4(5.0f, 5.0f, 5.0f, 5.0f)))
		return __LINE__;
	Temp = v128::Scalar_i32(42);
	if (!IsEqual(Temp, ivec4(42, 42, 42, 42)))
		return __LINE__;

	// Min_i32, Max_i32
	Temp = v128::Min_i32(v128::Load_i32(10, 5, 30, 15), v128::Load_i32(8, 12, 25, 20));
	if (!IsEqual(Temp, ivec4(8, 5, 25, 15)))
		return __LINE__;
	Temp = v128::Max_i32(v128::Load_i32(10, 5, 30, 15), v128::Load_i32(8, 12, 25, 20));
	if (!IsEqual(Temp, ivec4(10, 12, 30, 20)))
		return __LINE__;

	// Integer comparisons
	Temp = v128::CompareEQ_i32(v128::Load_i32(1, 2, 3, 4), v128::Load_i32(1, 5, 3, 8));
	if (!IsEqual(Temp, ivec4(-1, 0, -1, 0)))
		return __LINE__;
	Temp = v128::CompareG_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(0, 0, -1, 0)))
		return __LINE__;
	Temp = v128::CompareL_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(-1, 0, 0, -1)))
		return __LINE__;
	Temp = v128::CompareGE_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(0, -1, -1, 0)))
		return __LINE__;
	Temp = v128::CompareLE_i32(v128::Load_i32(10, 20, 30, 40), v128::Load_i32(15, 20, 25, 50));
	if (!IsEqual(Temp, ivec4(-1, -1, 0, -1)))
		return __LINE__;

	// v128util

	// Cross3
	Temp = v128util::Cross3(v128::Load(1.0f, 0.0f, 0.0f, 0.0f), v128::Load(0.0f, 1.0f, 0.0f, 0.0f));
	if (!IsEqual(Temp, vec4(0.0f, 0.0f, 1.0f, 0.0f)))
		return __LINE__;
	Temp = v128util::Cross3(v128::Load(1.0f, 2.0f, 3.0f, 0.0f), v128::Load(4.0f, 5.0f, 6.0f, 0.0f));
	if (!IsEqual(Temp, vec4(-3.0f, 6.0f, -3.0f, 0.0f)))
		return __LINE__;

	// Normalize3
	Temp = v128util::Normalize3(v128::Load(3.0f, 0.0f, 4.0f, 99.0f));
	if (!IsEqual(Temp, vec4(0.6f, 0.0f, 0.8f, 99.0f)))
		return __LINE__;

	// Normalize
	{
		const fp32 Len = FMath::Sqrt(1.0f + 4.0f + 4.0f + 4.0f);
		Temp = v128util::Normalize(v128::Load(1.0f, 2.0f, 2.0f, 2.0f));
		if (!IsEqual(Temp, vec4(1.0f / Len, 2.0f / Len, 2.0f / Len, 2.0f / Len)))
			return __LINE__;
	}

	// PerspectiveDivide
	Temp = v128util::PerspectiveDivide(v128::Load(2.0f, 4.0f, 6.0f, 2.0f));
	if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 1.0f)))
		return __LINE__;

	// HorizontalSum
	Temp = v128util::HorizontalSum(v128::Load(1.0f, 2.0f, 3.0f, 4.0f));
	if (!IsEqual(Temp, vec4(10.0f)))
		return __LINE__;

	// HorizontalSum3
	Temp = v128util::HorizontalSum3(v128::Load(1.0f, 2.0f, 3.0f, 100.0f));
	if (!IsEqual(Temp, vec4(6.0f)))
		return __LINE__;

	// Transpose (4x4 matrix transpose)
	{
		const v128 m0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 m1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 m2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 m3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		v128 t0, t1, t2, t3;

		v128util::Transpose(m0, m1, m2, m3, t0, t1, t2, t3);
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

		v128util::Transpose(m0, m1, m2, m3);
		if (!IsEqual(m0, vec4(1.0f, 5.0f, 9.0f, 13.0f)))
			return __LINE__;
		if (!IsEqual(m1, vec4(2.0f, 6.0f, 10.0f, 14.0f)))
			return __LINE__;
		if (!IsEqual(m2, vec4(3.0f, 7.0f, 11.0f, 15.0f)))
			return __LINE__;
		if (!IsEqual(m3, vec4(4.0f, 8.0f, 12.0f, 16.0f)))
			return __LINE__;
	}

	// Transpose (from array)
	{
		v128 mSrc[4] = {
			v128::Load(1.0f, 2.0f, 3.0f, 4.0f),
			v128::Load(5.0f, 6.0f, 7.0f, 8.0f),
			v128::Load(9.0f, 10.0f, 11.0f, 12.0f),
			v128::Load(13.0f, 14.0f, 15.0f, 16.0f)
		};
		v128 t0, t1, t2, t3;

		v128util::Transpose(mSrc, t0, t1, t2, t3);
		if (!IsEqual(t0, vec4(1.0f, 5.0f, 9.0f, 13.0f)))
			return __LINE__;
		if (!IsEqual(t1, vec4(2.0f, 6.0f, 10.0f, 14.0f)))
			return __LINE__;
		if (!IsEqual(t2, vec4(3.0f, 7.0f, 11.0f, 15.0f)))
			return __LINE__;
		if (!IsEqual(t3, vec4(4.0f, 8.0f, 12.0f, 16.0f)))
			return __LINE__;
	}

	// MulVT (vector * transposed matrix)
	{
		const v128 m0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 m1 = v128::Load(0.0f, 2.0f, 0.0f, 0.0f);
		const v128 m2 = v128::Load(0.0f, 0.0f, 3.0f, 0.0f);
		const v128 m3 = v128::Load(1.0f, 2.0f, 3.0f, 1.0f);
		const v128 vec = v128::Load(2.0f, 3.0f, 4.0f, 1.0f);

		const v128 result = v128util::TransformTransposed(m0, m1, m2, m3, vec);
		if (!IsEqual(result, vec4(3.0f, 8.0f, 15.0f, 1.0f)))
			return __LINE__;
	}

	// MulV (vector * matrix)
	{
		// Identity matrix test
		const v128 m0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 m1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 m2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 m3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 vec = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);

		const v128 result = v128util::Transform(m0, m1, m2, m3, vec);
		if (!IsEqual(result, vec4(5.0f, 6.0f, 7.0f, 8.0f)))
			return __LINE__;
	}

	// MulM (matrix multiplication)
	{
		// Identity matrix * any matrix = same matrix
		const v128 m1_0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 m1_1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 m1_2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 m1_3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);

		const v128 m2_0 = v128::Load(2.0f, 3.0f, 4.0f, 5.0f);
		const v128 m2_1 = v128::Load(6.0f, 7.0f, 8.0f, 9.0f);
		const v128 m2_2 = v128::Load(10.0f, 11.0f, 12.0f, 13.0f);
		const v128 m2_3 = v128::Load(14.0f, 15.0f, 16.0f, 17.0f);

		v128 r0, r1, r2, r3;
		v128util::MatrixMultiply(m1_0, m1_1, m1_2, m1_3, m2_0, m2_1, m2_2, m2_3, r0, r1, r2, r3);

		if (!IsEqual(r0, vec4(2.0f, 3.0f, 4.0f, 5.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(6.0f, 7.0f, 8.0f, 9.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(10.0f, 11.0f, 12.0f, 13.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(14.0f, 15.0f, 16.0f, 17.0f)))
			return __LINE__;
	}

	// MulM (scale matrix test)
	{
		const v128 scale_0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 scale_1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 scale_2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 scale_3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);

		const v128 m_0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 m_1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 m_2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 m_3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);

		v128 r0, r1, r2, r3;
		v128util::MatrixMultiply(scale_0, scale_1, scale_2, scale_3, m_0, m_1, m_2, m_3, r0, r1, r2, r3);

		if (!IsEqual(r0, vec4(2.0f, 4.0f, 6.0f, 8.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(15.0f, 18.0f, 21.0f, 24.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(36.0f, 40.0f, 44.0f, 48.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(13.0f, 14.0f, 15.0f, 16.0f)))
			return __LINE__;
	}

	return 0;
}