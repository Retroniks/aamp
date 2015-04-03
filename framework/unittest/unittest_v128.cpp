// ----------------------------------------------------------------
// File: unittest_v128.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Function:	v128_IsEqual
// Description: N/A
// ----------------------------------------------------------------
static bool v128_IsEqual(v128 v, fp32 x, fp32 y, fp32 z, fp32 w)
{
	const float Epsilon = 1e-4f;

	if (FMath::Abs(v128_Extract(v, 0) - x) > Epsilon)
		return false;
	if (FMath::Abs(v128_Extract(v, 1) - y) > Epsilon)
		return false;
	if (FMath::Abs(v128_Extract(v, 2) - z) > Epsilon)
		return false;
	if (FMath::Abs(v128_Extract(v, 3) - w) > Epsilon)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_v128
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_v128()
{
	const v128 Zero = v128_Zero();
	const v128 Const0 = v128_Construct(0.5f, 0.0f, 0.5f, 0.0f);
	const v128 Const1 = v128_Construct(0.0f, 0.5f, 0.0f, 0.5f);
	const v128 Const2 = v128_Construct(0.2f, 0.4f, 0.8f, 1.6f);
	const v128 Const3 = v128_Construct(0.4f, 0.3f, 0.2f, 0.1f);
	const v128 Const4 = v128_Construct(0.1f, 0.3f, 0.2f, 0.4f);

	v128 Temp;

	// Add, Sub
	Temp = v128_Sub(v128_Add(Const0, Const1), Const2);
	if (!v128_IsEqual(Temp, 0.3f, 0.1f, -0.3f, -1.1f))
		return 1;

	// Mul, Div
	Temp = v128_Div(v128_Mul(Const2, Const3), Const4);
	if (!v128_IsEqual(Temp, 0.8f, 0.4f, 0.8f, 0.4f))
		return 1;

	return 0;
}
F_UNITTEST_REGISTER("v128", FUnitTest_v128);
