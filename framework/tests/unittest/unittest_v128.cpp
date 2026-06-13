// ----------------------------------------------------------------
// File: unittest_v128.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "unittest_v128.inl"

#ifdef F_CPU_SIMD_EMULATED
#	error "F_CPU_SIMD_EMULATED should not be defined in this file"
#endif

// ----------------------------------------------------------------
// Function:	FUnitTest_v128
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_v128()
{												
	F_UNUSED v128Native::v128 CompileTest = v128Native::v128::Zero();

	return UnitTest_v128();
}
F_UNITTEST_REGISTER("v128", nullptr, FUnitTest_v128);
