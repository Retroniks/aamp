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
	const float32 Epsilon = FNumericLimits<float32>::GetEpsilonNormal();

	if (FMath::Abs(v128::Extract(a, 0) - b.x) > Epsilon)
		return false;
	if (FMath::Abs(v128::Extract(a, 1) - b.y) > Epsilon)
		return false;
	if (FMath::Abs(v128::Extract(a, 2) - b.z) > Epsilon)
		return false;
	if (FMath::Abs(v128::Extract(a, 3) - b.w) > Epsilon)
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
	const v128 Epsilon = v128::Scalar(FNumericLimits<float32>::GetEpsilonNormal());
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

	// NormalizeW
	Temp = v128util::NormalizeW(v128::Load(2.0f, 4.0f, 6.0f, 2.0f));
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

	// v128util::ColumnMajor::MatrixDeterminant

	// MatrixDeterminant - Identity matrix
	{
		const v128 id0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 id1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 id2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 id3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);

		const v128 Det = v128util::ColumnMajor::MatrixDeterminant(id0, id1, id2, id3);
		if (FMath::Abs(v128::Extract(Det, 0) - 1.0f) > 1e-4f)
			return __LINE__;
	}

	// MatrixDeterminant - Scale matrix
	{
		const v128 sc0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 sc1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 sc2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 sc3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);

		const v128 Det = v128util::ColumnMajor::MatrixDeterminant(sc0, sc1, sc2, sc3);
		if (FMath::Abs(v128::Extract(Det, 0) - 24.0f) > 1e-4f) // 2*3*4*1 = 24
			return __LINE__;
	}

	// MatrixDeterminant - Known test matrix
	{
		const v128 m0 = v128::Load(1.0f, 0.0f, 2.0f, -1.0f);
		const v128 m1 = v128::Load(3.0f, 0.0f, 0.0f, 5.0f);
		const v128 m2 = v128::Load(2.0f, 1.0f, 4.0f, -3.0f);
		const v128 m3 = v128::Load(1.0f, 0.0f, 5.0f, 0.0f);

		const v128 Det = v128util::ColumnMajor::MatrixDeterminant(m0, m1, m2, m3);
		if (FMath::Abs(v128::Extract(Det, 0) - 30.0f) > 1e-4f)
			return __LINE__;
	}

	// v128util::ColumnMajor::MatrixInverse

	// MatrixInverse - Identity matrix
	{
		const v128 Id0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 Id1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 Id2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 Id3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128util::ColumnMajor::MatrixInverse(Id0, Id1, Id2, Id3, Inv0, Inv1, Inv2, Inv3, Epsilon);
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

		bool bResult = v128util::ColumnMajor::MatrixInverse(Sc0, Sc1, Sc2, Sc3, Inv0, Inv1, Inv2, Inv3, Epsilon);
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
		// Use a non-singular matrix for this test
		const v128 M0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 M1 = v128::Load(0.0f, 2.0f, 0.0f, 0.0f);
		const v128 M2 = v128::Load(0.0f, 0.0f, 3.0f, 0.0f);
		const v128 M3 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128util::ColumnMajor::MatrixInverse(M0, M1, M2, M3, Inv0, Inv1, Inv2, Inv3, Epsilon);
		if (!bResult)
			return __LINE__;

		// Multiply original by inverse to get identity
		v128 R0, R1, R2, R3;
		v128util::ColumnMajor::MatrixMultiply(M0, M1, M2, M3, Inv0, Inv1, Inv2, Inv3, R0, R1, R2, R3);

		// Check if result is close to identity
		if (FMath::Abs(v128::Extract(R0, 0) - 1.0f) > 1e-4f)
			return __LINE__;
		if (FMath::Abs(v128::Extract(R1, 1) - 1.0f) > 1e-4f)
			return __LINE__;
		if (FMath::Abs(v128::Extract(R2, 2) - 1.0f) > 1e-4f)
			return __LINE__;
		if (FMath::Abs(v128::Extract(R3, 3) - 1.0f) > 1e-4f)
			return __LINE__;
		// Check off-diagonal elements are near zero
		if (FMath::Abs(v128::Extract(R0, 1)) > 1e-4f || FMath::Abs(v128::Extract(R0, 2)) > 1e-4f)
			return __LINE__;
	}

	// MatrixInverse - Singular matrix (should fail)
	{
		const v128 Z0 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		const v128 Z1 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		const v128 Z2 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		const v128 Z3 = v128::Load(0.0f, 0.0f, 0.0f, 0.0f);
		v128 Inv0, Inv1, Inv2, Inv3;

		bool bResult = v128util::ColumnMajor::MatrixInverse(Z0, Z1, Z2, Z3, Inv0, Inv1, Inv2, Inv3, Epsilon);
		if (bResult) // Should return false for zero matrix
			return __LINE__;
	}

	// v128util::ColumnMajor

	// ColumnMajor::Transform - Identity matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 col3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform - Scale matrix
	{
		const v128 col0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 4.0f, 0.0f);
		const v128 col3 = v128::Load(0.0f, 0.0f, 0.0f, 5.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		if (!IsEqual(Temp, vec4(2.0f, 6.0f, 12.0f, 20.0f)))
			return __LINE__;
	}

	// ColumnMajor::Transform - Translation matrix
	{
		const v128 col0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 col1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 col2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 col3 = v128::Load(5.0f, 6.0f, 7.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 1.0f);

		Temp = v128util::ColumnMajor::Transform(col0, col1, col2, col3, v);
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

		Temp = v128util::ColumnMajor::Transform(col0, col1, col2, col3, v);
		// Result: 1*col0 + 2*col1 + 3*col2 + 4*col3
		// = (1,2,3,4) + (10,12,14,16) + (27,30,33,36) + (52,56,60,64)
		// = (90, 100, 110, 120)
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

		Temp = v128util::ColumnMajor::TransformTransposed(col0, col1, col2, col3, v);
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

		Temp = v128util::ColumnMajor::TransformTransposed(col0, col1, col2, col3, v);
		// Transposed matrix rows become: (1,5,9,13), (2,6,10,14), (3,7,11,15), (4,8,12,16)
		// Result: 1*row0 + 2*row1 + 3*row2 + 4*row3
		// = (1,5,9,13) + (4,12,20,28) + (9,21,33,45) + (16,32,48,64)
		// = (30, 70, 110, 150)
		if (!IsEqual(Temp, vec4(30.0f, 70.0f, 110.0f, 150.0f)))
			return __LINE__;
	}

	// ColumnMajor::MatrixMultiply - Identity * Identity
	{
		const v128 id0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 id1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 id2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 id3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		v128 r0, r1, r2, r3;

		v128util::ColumnMajor::MatrixMultiply(id0, id1, id2, id3, id0, id1, id2, id3, r0, r1, r2, r3);
		if (!IsEqual(r0, vec4(1.0f, 0.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(0.0f, 1.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(0.0f, 0.0f, 1.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(0.0f, 0.0f, 0.0f, 1.0f)))
			return __LINE__;
	}

	// ColumnMajor::MatrixMultiply - Scale matrices
	{
		const v128 s1c0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 s1c1 = v128::Load(0.0f, 2.0f, 0.0f, 0.0f);
		const v128 s1c2 = v128::Load(0.0f, 0.0f, 2.0f, 0.0f);
		const v128 s1c3 = v128::Load(0.0f, 0.0f, 0.0f, 2.0f);
		const v128 s2c0 = v128::Load(3.0f, 0.0f, 0.0f, 0.0f);
		const v128 s2c1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 s2c2 = v128::Load(0.0f, 0.0f, 3.0f, 0.0f);
		const v128 s2c3 = v128::Load(0.0f, 0.0f, 0.0f, 3.0f);
		v128 r0, r1, r2, r3;

		v128util::ColumnMajor::MatrixMultiply(s1c0, s1c1, s1c2, s1c3, s2c0, s2c1, s2c2, s2c3, r0, r1, r2, r3);
		if (!IsEqual(r0, vec4(6.0f, 0.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(0.0f, 6.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(0.0f, 0.0f, 6.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(0.0f, 0.0f, 0.0f, 6.0f)))
			return __LINE__;
	}

	// ColumnMajor::MatrixMultiply - General matrices
	{
		const v128 m1c0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 m1c1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 m1c2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 m1c3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		const v128 m2c0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 m2c1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 m2c2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 m2c3 = v128::Load(1.0f, 1.0f, 1.0f, 1.0f);
		v128 r0, r1, r2, r3;

		v128util::ColumnMajor::MatrixMultiply(m1c0, m1c1, m1c2, m1c3, m2c0, m2c1, m2c2, m2c3, r0, r1, r2, r3);
		// Result columns should be: m1*m2col0, m1*m2col1, m1*m2col2, m1*m2col3
		// m1*m2col0 = m1c0*1 = (1,2,3,4)
		// m1*m2col1 = m1c1*1 = (5,6,7,8)
		// m1*m2col2 = m1c2*1 = (9,10,11,12)
		// m1*m2col3 = m1c0*1 + m1c1*1 + m1c2*1 + m1c3*1 = (28,32,36,40)
		if (!IsEqual(r0, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(5.0f, 6.0f, 7.0f, 8.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(9.0f, 10.0f, 11.0f, 12.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(28.0f, 32.0f, 36.0f, 40.0f)))
			return __LINE__;
	}

	// RowMajor::TransformTransposed - Identity matrix
	{
		const v128 row0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 row1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 row2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 row3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128util::RowMajor::TransformTransposed(row0, row1, row2, row3, v);
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// RowMajor::TransformTransposed - General matrix
	{
		const v128 row0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 row1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 row2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 row3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128util::RowMajor::TransformTransposed(row0, row1, row2, row3, v);
		// Result: 1*row0 + 2*row1 + 3*row2 + 4*row3
		// = (1,2,3,4) + (10,12,14,16) + (27,30,33,36) + (52,56,60,64)
		// = (90, 100, 110, 120)
		if (!IsEqual(Temp, vec4(90.0f, 100.0f, 110.0f, 120.0f)))
			return __LINE__;
	}

	// RowMajor::Transform - Identity matrix
	{
		const v128 row0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 row1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 row2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 row3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128util::RowMajor::Transform(row0, row1, row2, row3, v);
		if (!IsEqual(Temp, vec4(1.0f, 2.0f, 3.0f, 4.0f)))
			return __LINE__;
	}

	// RowMajor::Transform - General matrix
	{
		const v128 row0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 row1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 row2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 row3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		const v128 v = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);

		Temp = v128util::RowMajor::Transform(row0, row1, row2, row3, v);
		// Transposed columns become: (1,5,9,13), (2,6,10,14), (3,7,11,15), (4,8,12,16)
		// Result: 1*col0 + 2*col1 + 3*col2 + 4*col3
		// = (1,5,9,13) + (4,12,20,28) + (9,21,33,45) + (16,32,48,64)
		// = (30, 70, 110, 150)
		if (!IsEqual(Temp, vec4(30.0f, 70.0f, 110.0f, 150.0f)))
			return __LINE__;
	}

	// RowMajor::MatrixMultiply - Identity * Identity
	{
		const v128 id0 = v128::Load(1.0f, 0.0f, 0.0f, 0.0f);
		const v128 id1 = v128::Load(0.0f, 1.0f, 0.0f, 0.0f);
		const v128 id2 = v128::Load(0.0f, 0.0f, 1.0f, 0.0f);
		const v128 id3 = v128::Load(0.0f, 0.0f, 0.0f, 1.0f);
		v128 r0, r1, r2, r3;

		v128util::RowMajor::MatrixMultiply(id0, id1, id2, id3, id0, id1, id2, id3, r0, r1, r2, r3);
		if (!IsEqual(r0, vec4(1.0f, 0.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(0.0f, 1.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(0.0f, 0.0f, 1.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(0.0f, 0.0f, 0.0f, 1.0f)))
			return __LINE__;
	}

	// RowMajor::MatrixMultiply - Scale matrices
	{
		const v128 s1r0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 s1r1 = v128::Load(0.0f, 2.0f, 0.0f, 0.0f);
		const v128 s1r2 = v128::Load(0.0f, 0.0f, 2.0f, 0.0f);
		const v128 s1r3 = v128::Load(0.0f, 0.0f, 0.0f, 2.0f);
		const v128 s2r0 = v128::Load(3.0f, 0.0f, 0.0f, 0.0f);
		const v128 s2r1 = v128::Load(0.0f, 3.0f, 0.0f, 0.0f);
		const v128 s2r2 = v128::Load(0.0f, 0.0f, 3.0f, 0.0f);
		const v128 s2r3 = v128::Load(0.0f, 0.0f, 0.0f, 3.0f);
		v128 r0, r1, r2, r3;

		v128util::RowMajor::MatrixMultiply(s1r0, s1r1, s1r2, s1r3, s2r0, s2r1, s2r2, s2r3, r0, r1, r2, r3);
		if (!IsEqual(r0, vec4(6.0f, 0.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(0.0f, 6.0f, 0.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(0.0f, 0.0f, 6.0f, 0.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(0.0f, 0.0f, 0.0f, 6.0f)))
			return __LINE__;
	}

	// RowMajor::MatrixMultiply - General matrices
	{
		const v128 m1r0 = v128::Load(1.0f, 2.0f, 3.0f, 4.0f);
		const v128 m1r1 = v128::Load(5.0f, 6.0f, 7.0f, 8.0f);
		const v128 m1r2 = v128::Load(9.0f, 10.0f, 11.0f, 12.0f);
		const v128 m1r3 = v128::Load(13.0f, 14.0f, 15.0f, 16.0f);
		const v128 m2r0 = v128::Load(2.0f, 0.0f, 0.0f, 0.0f);
		const v128 m2r1 = v128::Load(0.0f, 2.0f, 0.0f, 0.0f);
		const v128 m2r2 = v128::Load(0.0f, 0.0f, 2.0f, 0.0f);
		const v128 m2r3 = v128::Load(0.0f, 0.0f, 0.0f, 2.0f);
		v128 r0, r1, r2, r3;

		v128util::RowMajor::MatrixMultiply(m1r0, m1r1, m1r2, m1r3, m2r0, m2r1, m2r2, m2r3, r0, r1, r2, r3);
		// Each row of m1 multiplied by scale matrix m2
		// row0 * m2 = (1*2, 2*2, 3*2, 4*2) = (2, 4, 6, 8)
		// row1 * m2 = (5*2, 6*2, 7*2, 8*2) = (10, 12, 14, 16)
		// row2 * m2 = (9*2, 10*2, 11*2, 12*2) = (18, 20, 22, 24)
		// row3 * m2 = (13*2, 14*2, 15*2, 16*2) = (26, 28, 30, 32)
		if (!IsEqual(r0, vec4(2.0f, 4.0f, 6.0f, 8.0f)))
			return __LINE__;
		if (!IsEqual(r1, vec4(10.0f, 12.0f, 14.0f, 16.0f)))
			return __LINE__;
		if (!IsEqual(r2, vec4(18.0f, 20.0f, 22.0f, 24.0f)))
			return __LINE__;
		if (!IsEqual(r3, vec4(26.0f, 28.0f, 30.0f, 32.0f)))
			return __LINE__;
	}

	return 0;
}
