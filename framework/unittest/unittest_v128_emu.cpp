// ----------------------------------------------------------------
// File: unittest_v128_emu.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#define F_CPU_SIMD_EMULATED
#include "unittest_v128.inl"

// ----------------------------------------------------------------
// Function:	FUnitTest_v128Emu
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_v128Emu()
{
	return UnitTest_v128();
}
F_UNITTEST_REGISTER("v128Emu", FUnitTest_v128Emu);

#undef F_CPU_SIMD_EMULATED
