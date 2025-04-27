// ----------------------------------------------------------------
// File: unittest_v128.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_DEBUG
#	define F_CPU_SIMD_EMULATED
#endif

#include <framework/base/cpu/v128.h>
#include <framework/base/math/vec4.h>
#include "unittester.h"

const fp32 EqualEpsilon = 1e-4f;

// ----------------------------------------------------------------
// Function:	IsEqual
// Description: N/A
// ----------------------------------------------------------------
static bool IsEqual(v128 a, vec4 b)
{
	if (FMath::Abs(v128_Extract(a, 0) - b.x) > EqualEpsilon)
		return false;
	if (FMath::Abs(v128_Extract(a, 1) - b.y) > EqualEpsilon)
		return false;
	if (FMath::Abs(v128_Extract(a, 2) - b.z) > EqualEpsilon)
		return false;
	if (FMath::Abs(v128_Extract(a, 3) - b.w) > EqualEpsilon)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	IsEqual
// Description: N/A
// ----------------------------------------------------------------
static bool IsEqual(v128 a, ivec4 b)
{
	if (v128_Extract_i32(a, 0) != b.x)
		return false;
	if (v128_Extract_i32(a, 1) != b.y)
		return false;
	if (v128_Extract_i32(a, 2) != b.z)
		return false;
	if (v128_Extract_i32(a, 3) != b.w)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_v128
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_v128()
{
	const v128 Const0 = v128_Load(0.5f, 0.0f, 0.5f, 0.0f);
	const v128 Const1 = v128_Load(0.0f, 0.5f, 0.0f, 0.5f);
	const v128 Const2 = v128_Load(0.2f, 0.4f, 0.8f, 1.6f);
	const v128 Const3 = v128_Load(0.4f, 0.3f, 0.2f, 0.1f);
	const v128 Const4 = v128_Load(0.1f, 0.3f, 0.2f, 0.4f);

	v128 Temp;
	v128 Temp2;

	// Add, Sub, Mul, Div
	Temp = v128_Sub(v128_Add(Const0, Const1), Const2);
	Temp = v128_Div(v128_Mul(Temp, Const3), Const4);
	if (!IsEqual(Temp, vec4(1.2f, 0.1f, -0.3f, -0.275f)))
		return 1;

	// Rcp, MAdd
	Temp = v128_Rcp(Temp);
	Temp = v128_MAdd(Temp, Const0, Const1);
	if (!IsEqual(Temp, vec4(0.41666666666f, 0.5f, -1.6666666666f, 0.5f)))
		return 2;

	// Min, Max
	Temp = v128_Min(Temp, Const4);
	Temp = v128_Max(Temp, Const0);
	if (!IsEqual(Temp, vec4(0.5f, 0.3f, 0.5f, 0.4f)))
		return 3;

	// Dot3, Dot4
	Temp = v128_Dot3(Const2, Const3);
	if (!IsEqual(Temp, vec4(0.36f)))
		return 4;
	Temp = v128_Dot4(Const2, Const3);
	if (!IsEqual(Temp, vec4(0.52f)))
		return 5;

	// Compare
	Temp = v128_CmpGE(v128_Load(1.0f, 2.0f, 3.0f, 4.0f), v128_Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, -1, -1, 0)))
		return 5;
	Temp = v128_CmpG(v128_Load(1.0f, 2.0f, 3.0f, 4.0f), v128_Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, -1, 0, 0)))
		return 6;
	Temp = v128_CmpLE(v128_Load(1.0f, 2.0f, 3.0f, 4.0f), v128_Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, 0, -1, -1)))
		return 7;
	Temp = v128_CmpL(v128_Load(1.0f, 2.0f, 3.0f, 4.0f), v128_Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(-1, 0, 0, -1)))
		return 8;
	Temp = v128_CmpEQ(v128_Load(1.0f, 2.0f, 3.0f, 4.0f), v128_Load(1.1f, -2.0f, 3.0f, 10.0f));
	if (!IsEqual(Temp, ivec4(0, 0, -1, 0)))
		return 9;

	// Rotate
	Temp = v128_RotR(v128_Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(4, 1, 2, 3)))
		return 10;
	Temp = v128_RotR2(v128_Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(3, 4, 1, 2)))
		return 11;
	Temp = v128_RotL(v128_Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(2, 3, 4, 1)))
		return 12;
	Temp = v128_RotL2(v128_Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(3, 4, 1, 2)))
		return 13;

	// Splat
	Temp = v128_Load_i32(1, 2, 3, 4);
	if (!IsEqual(v128_Splat(Temp, 0), ivec4(1)))
		return 14;
	if (!IsEqual(v128_Splat(Temp, 1), ivec4(2)))
		return 15;
	if (!IsEqual(v128_Splat(Temp, 2), ivec4(3)))
		return 16;
	if (!IsEqual(v128_Splat(Temp, 3), ivec4(4)))
		return 17;

	// Mux
	Temp = v128_MuxLow(v128_Load_i32(1, 2, 3, 4), v128_Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 5, 6)))
		return 18;
	Temp = v128_MuxHigh(v128_Load_i32(1, 2, 3, 4), v128_Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 4, 7, 8)))
		return 19;

	// Merge
	Temp = v128_MergeLow(v128_Load_i32(1, 2, 3, 4), v128_Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 5, 2, 6)))
		return 20;
	Temp = v128_MergeHigh(v128_Load_i32(1, 2, 3, 4), v128_Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(3, 7, 4, 8)))
		return 21;

	// Shuffle
	Temp = v128_Shuffle1(v128_Load_i32(1, 2, 3, 4), 2, 0, 3, 1);
	if (!IsEqual(Temp, ivec4(3, 1, 4, 2)))
		return 22;

	// And, Or, Not
	Temp = v128_And(v128_Load_i32(255, 255, 255, 255), v128_Load_i32(32, 64, 128, 256));
	if (!IsEqual(Temp, ivec4(32, 64, 128, 0)))
		return 23;
	Temp = v128_Or(v128_Load_i32(1, 1, 1, 1), v128_Load_i32(32, 64, 128, 256));
	if (!IsEqual(Temp, ivec4(33, 65, 129, 257)))
		return 24;
	Temp = v128_Not(v128_Load_i32(1, 2, 3, 4));
	if (!IsEqual(Temp, ivec4(~1, ~2, ~3, ~4)))
		return 25;

	// ShiftLeftByte
	Temp = v128_ShiftLeftByte(v128_Load_i32(1, 2, 3, 4), 1);
	if (!IsEqual(Temp, ivec4(256, 512, 768, 1024)))
		return 26;

	// SelMsk, MskW
	Temp = v128_SelMsk(v128_Load_i32(0, ~0, 0, ~0), v128_Load_i32(1, 2, 3, 4), v128_Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(5, 2, 7, 4)))
		return 27;
	Temp = v128_MskW(v128_Load_i32(1, 2, 3, 4), v128_Load_i32(5, 6, 7, 8));
	if (!IsEqual(Temp, ivec4(1, 2, 3, 8)))
		return 28;

	// Extract
	Temp = v128_Load(0.0f, 1.0f, 2.0f, 3.0f);
	Temp2 = v128_Load_i32(0, 1, 2, 3);
	for (uint8 i = 0; i < 4; i++)
	{
		if (v128_Extract(Temp, i) != fp32(i))
			return 29;
		if (v128_Extract_i32(Temp2, i) != i)
			return 30;
	}

	// Store
	vec4 FloatVector;
	ivec4 IntVector;
	v128_Store(Temp, &FloatVector[0]);
	v128_Store_i32(Temp2, &IntVector[0]);
	if (FloatVector != vec4(0.0f, 1.0f, 2.0f, 3.0f))
		return 31;
	if (IntVector != ivec4(0, 1, 2, 3))
		return 32;

	// Pack
	if (v128_Pack_uint8(v128_Load(7.0f, -1.0f, 256.0f, -256.0f)) != 0xFF0007)
		return 33;
	if (v128_Pack_int8(v128_Load(7.0f, -1.0f, 256.0f, -256.0f)) != 0x807FFF07)
		return 34;
	if (v128_Pack_uint8(v128_Load(-1.5f, 1.5f, -2.5f, -2.5f)) != 0x100)
		return 35;

	// Conv
	Temp = v128_Conv_f32toi32(v128_Load(-1.1f, 1.1f, -1.9f, 1.9f));
	if (!IsEqual(Temp, ivec4(-1, 1, -1, 1)))
		return 36;
	Temp = v128_Conv_f32toi32(v128_Load(-1.5f, 1.5f, -2.5f, 2.5f));
	if (!IsEqual(Temp, ivec4(-1, 1, -2, 2)))
		return 37;
	Temp = v128_Conv_i32tof32(v128_Load_i32(1, -2, 3, -4));
	if (!IsEqual(Temp, vec4(1.0f, -2.0f, 3.0f, -4.0f)))
		return 38;

	return 0;
}
F_UNITTEST_REGISTER("v128", FUnitTest_v128);
