// ----------------------------------------------------------------
// File: unittest_cpu.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/base.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFCpu_ByteSwap
// Description:	N/A
// ----------------------------------------------------------------
static int TestFCpu_ByteSwap()
{
	if (FCpu::ByteSwap16(0x1234) != 0x3412)
		return __LINE__;
	if (FCpu::ByteSwap16(0xFF00) != 0x00FF)
		return __LINE__;
	if (FCpu::ByteSwap16(0x0000) != 0x0000)
		return __LINE__;
	if (FCpu::ByteSwap16(0xFFFF) != 0xFFFF)
		return __LINE__;

	if (FCpu::ByteSwap32(0x12345678) != 0x78563412)
		return __LINE__;
	if (FCpu::ByteSwap32(0xFF000000) != 0x000000FF)
		return __LINE__;
	if (FCpu::ByteSwap32(0x00000000) != 0x00000000)
		return __LINE__;
	if (FCpu::ByteSwap32(0xFFFFFFFF) != 0xFFFFFFFF)
		return __LINE__;

	if (FCpu::ByteSwap64(0x0123456789ABCDEFULL) != 0xEFCDAB8967452301ULL)
		return __LINE__;
	if (FCpu::ByteSwap64(0xFF00000000000000ULL) != 0x00000000000000FFULL)
		return __LINE__;
	if (FCpu::ByteSwap64(0x0000000000000000ULL) != 0x0000000000000000ULL)
		return __LINE__;
	if (FCpu::ByteSwap64(0xFFFFFFFFFFFFFFFFULL) != 0xFFFFFFFFFFFFFFFFULL)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCpu", "ByteSwap", TestFCpu_ByteSwap);

// ----------------------------------------------------------------
// Function:	TestFNumericLimits
// Description:	N/A
// ----------------------------------------------------------------
static int TestFNumericLimits()
{
	if (FNumericLimits<int8>::GetMin() != -128 || FNumericLimits<int8>::GetMax() != 127)
		return __LINE__;
	if (FNumericLimits<int16>::GetMin() != -32768 || FNumericLimits<int16>::GetMax() != 32767)
		return __LINE__;
	if (FNumericLimits<int32>::GetMin() != -2147483647 - 1 || FNumericLimits<int32>::GetMax() != 2147483647)
		return __LINE__;
	if (FNumericLimits<int64>::GetMin() != -9223372036854775807ll - 1 || FNumericLimits<int64>::GetMax() != 9223372036854775807ll)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FNumericLimits", nullptr, TestFNumericLimits);

// ----------------------------------------------------------------
// Function:	TestFCpu_BitScanForward
// Description:	N/A
// ----------------------------------------------------------------
static int TestFCpu_BitScanForward()
{
	if (FCpu::BitScanForward32(0x00000001) != 0)
		return __LINE__;
	if (FCpu::BitScanForward32(0x00000002) != 1)
		return __LINE__;
	if (FCpu::BitScanForward32(0x00000100) != 8)
		return __LINE__;
	if (FCpu::BitScanForward32(0x80000000) != 31)
		return __LINE__;
	if (FCpu::BitScanForward32(0x00000006) != 1)
		return __LINE__;

	if (FCpu::BitScanForward64(0x0000000000000001ULL) != 0)
		return __LINE__;
	if (FCpu::BitScanForward64(0x0000000000000002ULL) != 1)
		return __LINE__;
	if (FCpu::BitScanForward64(0x0000000100000000ULL) != 32)
		return __LINE__;
	if (FCpu::BitScanForward64(0x8000000000000000ULL) != 63)
		return __LINE__;
	if (FCpu::BitScanForward64(0x0000000600000000ULL) != 33)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCpu", "BitScanForward", TestFCpu_BitScanForward);

// ----------------------------------------------------------------
// Function:	TestFCpu_BitScanReverse
// Description:	N/A
// ----------------------------------------------------------------
static int TestFCpu_BitScanReverse()
{
	if (FCpu::BitScanReverse32(0x00000001) != 0)
		return __LINE__;
	if (FCpu::BitScanReverse32(0x00000002) != 1)
		return __LINE__;
	if (FCpu::BitScanReverse32(0x00000100) != 8)
		return __LINE__;
	if (FCpu::BitScanReverse32(0x80000000) != 31)
		return __LINE__;
	if (FCpu::BitScanReverse32(0x00000006) != 2)
		return __LINE__;

	if (FCpu::BitScanReverse64(0x0000000000000001ULL) != 0)
		return __LINE__;
	if (FCpu::BitScanReverse64(0x0000000000000002ULL) != 1)
		return __LINE__;
	if (FCpu::BitScanReverse64(0x0000000100000000ULL) != 32)
		return __LINE__;
	if (FCpu::BitScanReverse64(0x8000000000000000ULL) != 63)
		return __LINE__;
	if (FCpu::BitScanReverse64(0x0000000600000000ULL) != 34)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCpu", "BitScanReverse", TestFCpu_BitScanReverse);

// ----------------------------------------------------------------
// Function:	TestFCpu_PopCount
// Description:	N/A
// ----------------------------------------------------------------
static int TestFCpu_PopCount()
{
	if (FCpu::PopCount32(0x00000000) != 0)
		return __LINE__;
	if (FCpu::PopCount32(0x00000001) != 1)
		return __LINE__;
	if (FCpu::PopCount32(0x55555555) != 16)
		return __LINE__;
	if (FCpu::PopCount32(0xAAAAAAAA) != 16)
		return __LINE__;
	if (FCpu::PopCount32(0xFFFFFFFF) != 32)
		return __LINE__;

	if (FCpu::PopCount64(0x0000000000000000ULL) != 0)
		return __LINE__;
	if (FCpu::PopCount64(0x0000000000000001ULL) != 1)
		return __LINE__;
	if (FCpu::PopCount64(0x5555555555555555ULL) != 32)
		return __LINE__;
	if (FCpu::PopCount64(0xAAAAAAAAAAAAAAAAULL) != 32)
		return __LINE__;
	if (FCpu::PopCount64(0xFFFFFFFFFFFFFFFFULL) != 64)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCpu", "PopCount", TestFCpu_PopCount);

// ----------------------------------------------------------------
// Function:	TestFCpu_Prefetch
// Description:	N/A
// ----------------------------------------------------------------
static int TestFCpu_Prefetch()
{
	uint8 aBuf[256];
	FCpu::Prefetch(aBuf);
	FCpu::Prefetch(aBuf + 128);
	return 0;
}
F_UNITTEST_REGISTER("FCpu", "Prefetch", TestFCpu_Prefetch);

// ----------------------------------------------------------------
// Function:	TestFCpu_Thread_Flags
// Description:	N/A
// ----------------------------------------------------------------
static int TestFCpu_Thread_Flags()
{
	const auto SavedFlags = FCpu::Thread::GetFlags();

	// Verify GetFlags reflects what was set
	FCpu::Thread::SetFlags(FCpu::Thread::FLAG_FTZ);
	if (FCpu::Thread::GetFlags() != FCpu::Thread::FLAG_FTZ)
		return __LINE__;

	FCpu::Thread::SetFlags(0);
	if (FCpu::Thread::GetFlags() != 0)
		return __LINE__;

	// FLT_MIN * 0.5 produces a subnormal — volatile forces runtime evaluation
	volatile float32 A = FLT_MIN;
	volatile float32 Half = 0.5f;

	// FTZ OFF: subnormal result must survive
	FCpu::Thread::SetFlags(0);
	volatile float32 WithoutFTZ = A * Half;
	if (WithoutFTZ == 0.0f)
		return __LINE__; // denormal should not be flushed

	// FTZ ON: subnormal result must be flushed to zero
	FCpu::Thread::SetFlags(FCpu::Thread::FLAG_FTZ);
	volatile float32 WithFTZ = A * Half;
	if (WithFTZ != 0.0f)
		return __LINE__; // denormal should have been flushed

	FCpu::Thread::SetFlags(SavedFlags);
	return 0;
}
F_UNITTEST_REGISTER("FCpu", "Thread::SetFlags", TestFCpu_Thread_Flags);

// ----------------------------------------------------------------
// Function:	TestFByteSwapUtil
// Description:	N/A
// ----------------------------------------------------------------
static int TestFByteSwapUtil()
{
	// ---- Size 1: no-op for all types ----
	{
		uint8 V = 0xAB;
		FByteSwapUtil<uint8, 1>::Swap(V);
		if (V != 0xAB)
			return __LINE__;

		int8 S = (int8)0x7F;
		FByteSwapUtil<int8, 1>::Swap(S);
		if (S != (int8)0x7F)
			return __LINE__;
	}

	// ---- Size 2: uint16 ----
	{
		uint16 V = 0x1234;
		FByteSwapUtil<uint16, 2>::Swap(V);
		if (V != 0x3412)
			return __LINE__;

		// double-swap must restore original
		FByteSwapUtil<uint16, 2>::Swap(V);
		if (V != 0x1234)
			return __LINE__;

		uint16 Zeros = 0x0000;
		FByteSwapUtil<uint16, 2>::Swap(Zeros);
		if (Zeros != 0x0000)
			return __LINE__;

		uint16 AllOnes = 0xFFFF;
		FByteSwapUtil<uint16, 2>::Swap(AllOnes);
		if (AllOnes != 0xFFFF)
			return __LINE__;
	}

	// ---- Size 4: uint32 ----
	{
		uint32 V = 0x12345678;
		FByteSwapUtil<uint32, 4>::Swap(V);
		if (V != 0x78563412)
			return __LINE__;

		FByteSwapUtil<uint32, 4>::Swap(V);
		if (V != 0x12345678)
			return __LINE__;

		uint32 Zeros = 0x00000000;
		FByteSwapUtil<uint32, 4>::Swap(Zeros);
		if (Zeros != 0x00000000)
			return __LINE__;

		uint32 AllOnes = 0xFFFFFFFF;
		FByteSwapUtil<uint32, 4>::Swap(AllOnes);
		if (AllOnes != 0xFFFFFFFF)
			return __LINE__;
	}

	// ---- Size 4: float32 (reinterpret bits) ----
	{
		// 0x3F800000 == 1.0f; swapped: 0x0000803F
		union { float32 F; uint32 Bits; } U;
		U.F = 1.0f;
		FByteSwapUtil<float32, 4>::Swap(U.F);
		if (U.Bits != 0x0000803F)
			return __LINE__;

		// double-swap must restore 1.0f
		FByteSwapUtil<float32, 4>::Swap(U.F);
		if (U.F != 1.0f)
			return __LINE__;
	}

	// ---- Size 8: uint64 ----
	{
		uint64 V = 0x0123456789ABCDEFULL;
		FByteSwapUtil<uint64, 8>::Swap(V);
		if (V != 0xEFCDAB8967452301ULL)
			return __LINE__;

		FByteSwapUtil<uint64, 8>::Swap(V);
		if (V != 0x0123456789ABCDEFULL)
			return __LINE__;

		uint64 Zeros = 0x0000000000000000ULL;
		FByteSwapUtil<uint64, 8>::Swap(Zeros);
		if (Zeros != 0x0000000000000000ULL)
			return __LINE__;

		uint64 AllOnes = 0xFFFFFFFFFFFFFFFFULL;
		FByteSwapUtil<uint64, 8>::Swap(AllOnes);
		if (AllOnes != 0xFFFFFFFFFFFFFFFFULL)
			return __LINE__;
	}

	// ---- Generic fallback (size 3) ----
	{
		struct LTriByte { uint8 m_aBytes[3]; };
		LTriByte V;
		V.m_aBytes[0] = 0x11;
		V.m_aBytes[1] = 0x22;
		V.m_aBytes[2] = 0x33;

		FByteSwapUtil<LTriByte, 3>::Swap(V);
		if (V.m_aBytes[0] != 0x33) return __LINE__;
		if (V.m_aBytes[1] != 0x22) return __LINE__;
		if (V.m_aBytes[2] != 0x11) return __LINE__;

		// double-swap restores original
		FByteSwapUtil<LTriByte, 3>::Swap(V);
		if (V.m_aBytes[0] != 0x11) return __LINE__;
		if (V.m_aBytes[1] != 0x22) return __LINE__;
		if (V.m_aBytes[2] != 0x33) return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FByteSwapUtil", nullptr, TestFByteSwapUtil);
