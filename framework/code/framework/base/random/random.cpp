// ----------------------------------------------------------------
// File: random.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <base/system/system.h>
#include <base/math/math.h>
#include "random.h"

thread_local FRandom FRandom::ms_Global(FRandom::LSeed::RANDOM);

// ----------------------------------------------------------------
// Function:	SplitMix64
// Description:	Used for state initialization
// ----------------------------------------------------------------
static F_INLINE uint64 SplitMix64(uint64& State)
{
	uint64 Z = (State += 0x9e3779b97f4a7c15ULL);
	Z = (Z ^ (Z >> 30)) * 0xbf58476d1ce4e5b9ULL;
	Z = (Z ^ (Z >> 27)) * 0x94d049bb133111ebULL;
	return Z ^ (Z >> 31);
}

// ----------------------------------------------------------------
// Function:	FRandom
// Description:	Default constructor with fixed seed
// ----------------------------------------------------------------
FRandom::FRandom(LSeed SeedType)
{
	if (SeedType == LSeed::DEFAULT)
		Initialize(0x123456789ABCDEF0ULL);
	else
		SeedRandom();
}

// ----------------------------------------------------------------
// Function:	FRandom
// Description:	Constructor with custom seed
// ----------------------------------------------------------------
FRandom::FRandom(uint64 Seed)
{
	Initialize(Seed);
}

// ----------------------------------------------------------------
// Function:	Seed
// Description:	Re-seed the generator
// ----------------------------------------------------------------
void FRandom::Seed(uint64 Seed)
{
	Initialize(Seed);
}

// ----------------------------------------------------------------
// Function:	SeedRandom
// Description:	Seed from clock and thread ID
// ----------------------------------------------------------------
void FRandom::SeedRandom()
{
	const uint64 Clock = FPlatform::GetPerformanceCounter();
	const uint64 ThreadId = uint64(FPlatform::GetCallingThreadId());

	Initialize(Clock, ThreadId);
}

// ----------------------------------------------------------------
// Function:	Jump
// Description:	Jump ahead 2^128 calls (for parallel streams)
// ----------------------------------------------------------------
void FRandom::Jump()
{
	static constexpr uint64 JUMP[] = {
		0x180ec6d33cfd0abaULL,
		0xd5a61266f0c9392cULL,
		0xa9582618e03fc9aaULL,
		0x39abdc4529b1661cULL
	};

	uint64 S0 = 0, S1 = 0, S2 = 0, S3 = 0;

	for (int i = 0; i < 4; i++)
	{
		for (int b = 0; b < 64; b++)
		{
			if (JUMP[i] & (1ULL << b))
			{
				S0 ^= m_aState[0];
				S1 ^= m_aState[1];
				S2 ^= m_aState[2];
				S3 ^= m_aState[3];
			}
			Next();
		}
	}

	m_aState[0] = S0;
	m_aState[1] = S1;
	m_aState[2] = S2;
	m_aState[3] = S3;
}

// ----------------------------------------------------------------
// Function:	LongJump
// Description:	Jump ahead 2^192 calls
// ----------------------------------------------------------------
void FRandom::LongJump()
{
	static constexpr uint64 LONG_JUMP[] = {
		0x76e15d3efefdcbbfULL,
		0xc5004e441c522fb3ULL,
		0x77710069854ee241ULL,
		0x39109bb02acbe635ULL
	};

	uint64 S0 = 0, S1 = 0, S2 = 0, S3 = 0;

	for (int i = 0; i < 4; i++)
	{
		for (int b = 0; b < 64; b++)
		{
			if (LONG_JUMP[i] & (1ULL << b))
			{
				S0 ^= m_aState[0];
				S1 ^= m_aState[1];
				S2 ^= m_aState[2];
				S3 ^= m_aState[3];
			}
			Next();
		}
	}

	m_aState[0] = S0;
	m_aState[1] = S1;
	m_aState[2] = S2;
	m_aState[3] = S3;
}

// ----------------------------------------------------------------
// Function:	RandomFloat32
// Description:	Generate random float32 in [0, 1]
// ----------------------------------------------------------------
float32 FRandom::RandomFloat32()
{
	// Use upper 24 bits for float32 (mantissa precision)
	constexpr uint64 Shift = 40; // 64 - 24
	constexpr float32 Scale = 1.0f / 16777215.0f; // 2^24 - 1
	return float32(Next() >> Shift) * Scale;
}

// ----------------------------------------------------------------
// Function:	RandomFloat32
// Description:	Generate random float32 in [Min, Max]
// ----------------------------------------------------------------
float32 FRandom::RandomFloat32(float32 Min, float32 Max)
{
	F_ASSERT(Min <= Max);
	return Min + (Max - Min) * RandomFloat32();
}

// ----------------------------------------------------------------
// Function:	RandomFloat32Exc
// Description:	Generate random float32 in [0, 1)
// ----------------------------------------------------------------
float32 FRandom::RandomFloat32Exc()
{
	// Use upper 24 bits, scale to [0, 1)
	constexpr uint64 Shift = 40;
	constexpr float32 Scale = 0x1.0p-24f; // 1 / 2^24
	return float32(Next() >> Shift) * Scale;
}

// ----------------------------------------------------------------
// Function:	RandomFloat32Exc
// Description:	Generate random float32 in [Min, Max)
// ----------------------------------------------------------------
float32 FRandom::RandomFloat32Exc(float32 Min, float32 Max)
{
	F_ASSERT(Min <= Max);
	return Min + (Max - Min) * RandomFloat32Exc();
}

// ----------------------------------------------------------------
// Function:	RandomFloat32DblExc
// Description:	Generate random float32 in (0, 1)
// ----------------------------------------------------------------
float32 FRandom::RandomFloat32DblExc()
{
	// Add 0.5 and scale to (0, 1)
	constexpr uint64 Shift = 40;
	constexpr float32 Offset = 0.5f;
	constexpr float32 Scale = 0x1.0p-24f;
	return (float32(Next() >> Shift) + Offset) * Scale;
}

// ----------------------------------------------------------------
// Function:	RandomFloat32DblExc
// Description:	Generate random float32 in (Min, Max)
// ----------------------------------------------------------------
float32 FRandom::RandomFloat32DblExc(float32 Min, float32 Max)
{
	F_ASSERT(Min <= Max);
	return Min + (Max - Min) * RandomFloat32DblExc();
}

// ----------------------------------------------------------------
// Function:	RandomFloat64
// Description:	Generate random float64 in [0, 1]
// ----------------------------------------------------------------
float64 FRandom::RandomFloat64()
{
	// Use upper 53 bits for double precision (mantissa precision)
	constexpr uint64 Shift = 11; // 64 - 53
	constexpr float64 Scale = 1.0 / 9007199254740991.0; // 2^53 - 1
	return float64(Next() >> Shift) * Scale;
}

// ----------------------------------------------------------------
// Function:	RandomFloat64
// Description:	Generate random float64 in [Min, Max]
// ----------------------------------------------------------------
float64 FRandom::RandomFloat64(float64 Min, float64 Max)
{
	F_ASSERT(Min <= Max);
	return Min + (Max - Min) * RandomFloat64();
}

// ----------------------------------------------------------------
// Function:	RandomFloat64Exc
// Description:	Generate random float64 in [0, 1)
// ----------------------------------------------------------------
float64 FRandom::RandomFloat64Exc()
{
	// Use upper 53 bits, scale to [0, 1)
	constexpr uint64 Shift = 11;
	constexpr float64 Scale = 0x1.0p-53; // 1 / 2^53
	return float64(Next() >> Shift) * Scale;
}

// ----------------------------------------------------------------
// Function:	RandomFloat64Exc
// Description:	Generate random float64 in [Min, Max)
// ----------------------------------------------------------------
float64 FRandom::RandomFloat64Exc(float64 Min, float64 Max)
{
	F_ASSERT(Min <= Max);
	return Min + (Max - Min) * RandomFloat64Exc();
}

// ----------------------------------------------------------------
// Function:	RandomFloat64DblExc
// Description:	Generate random float64 in (0, 1)
// ----------------------------------------------------------------
float64 FRandom::RandomFloat64DblExc()
{
	// Add 0.5 and scale to (0, 1)
	constexpr uint64 Shift = 11;
	constexpr float64 Offset = 0.5;
	constexpr float64 Scale = 0x1.0p-53;
	return (float64(Next() >> Shift) + Offset) * Scale;
}

// ----------------------------------------------------------------
// Function:	RandomFloat64DblExc
// Description:	Generate random float64 in (Min, Max)
// ----------------------------------------------------------------
float64 FRandom::RandomFloat64DblExc(float64 Min, float64 Max)
{
	F_ASSERT(Min <= Max);
	return Min + (Max - Min) * RandomFloat64DblExc();
}

// ----------------------------------------------------------------
// Function:	RandomInt32
// Description:	Generate random 32-bit signed integer
// ----------------------------------------------------------------
int32 FRandom::RandomInt32()
{
	return int32(RandomUInt32());
}

// ----------------------------------------------------------------
// Function:	RandomInt32
// Description:	Generate random int32 in [Min, Max]
// ----------------------------------------------------------------
int32 FRandom::RandomInt32(int32 Min, int32 Max)
{
	F_ASSERT(Min <= Max);
	if (Min == Max)
		return Min;

	const uint32 Range = uint32(int64(Max) - int64(Min));
	return Min + int32(RandomUInt32(0u, Range));
}

// ----------------------------------------------------------------
// Function:	RandomUInt32
// Description:	Generate random 32-bit unsigned integer
// ----------------------------------------------------------------
uint32 FRandom::RandomUInt32()
{
	return uint32(Next());
}

// ----------------------------------------------------------------
// Function:	RandomUInt32
// Description:	Generate random uint32 in [Min, Max]
// ----------------------------------------------------------------
uint32 FRandom::RandomUInt32(uint32 Min, uint32 Max)
{
	F_ASSERT(Min <= Max);
	if (Min == Max)
		return Min;

	const uint32 Range = Max - Min;
	if (Range == FNumericLimits<uint32>::GetMax())
		return RandomUInt32(); // full range, unbiased, avoids overflow

	// Lemire's method for 32-bit
	uint32 X = RandomUInt32();
	uint64 M = uint64(X) * uint64(Range + 1);
	uint32 L = uint32(M);

	if (L <= Range)
	{
		const uint32 T = (0u - Range - 1u) % (Range + 1);
		while (L < T)
		{
			X = RandomUInt32();
			M = uint64(X) * uint64(Range + 1);
			L = uint32(M);
		}
	}

	return Min + uint32(M >> 32);
}

// ----------------------------------------------------------------
// Function:	RandomInt64
// Description:	Generate random 64-bit signed integer
// ----------------------------------------------------------------
int64 FRandom::RandomInt64()
{
	return int64(Next());
}

// ----------------------------------------------------------------
// Function:	RandomInt64
// Description:	Generate random int64 in [Min, Max]
// ----------------------------------------------------------------
int64 FRandom::RandomInt64(int64 Min, int64 Max)
{
	F_ASSERT(Min <= Max);
	if (Min == Max)
		return Min;

	// Convert to unsigned range
	const uint64 Range = uint64(Max) - uint64(Min);
	return Min + int64(RandomUInt64(0ull, Range));
}

// ----------------------------------------------------------------
// Function:	RandomUInt64
// Description:	Generate random 64-bit unsigned integer
// ----------------------------------------------------------------
uint64 FRandom::RandomUInt64()
{
	return Next();
}

// ----------------------------------------------------------------
// Function:	RandomUInt64
// Description:	Generate random uint64 in [Min, Max]
// ----------------------------------------------------------------
uint64 FRandom::RandomUInt64(uint64 Min, uint64 Max)
{
	F_ASSERT(Min <= Max);
	if (Min == Max)
		return Min;

	const uint64 Range = Max - Min;
	if (Range == FNumericLimits<uint64>::GetMax())
		return Next();

	const uint64 Bound = Range + 1; // Non-zero here
	const uint64 Limit = uint64(-1) - (uint64(-1) % Bound);

	uint64 X;
	do
	{
		X = Next();
	}
	while (X >= Limit);

	return Min + (X % Bound);
}

// ----------------------------------------------------------------
// Function:	RotateLeft
// Description:	Rotate bits left by K positions
// ----------------------------------------------------------------
constexpr uint64 FRandom::RotateLeft(uint64 X, int K)
{
	return (X << K) | (X >> (64 - K));
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	Initialize 256-bit state from seed
// ----------------------------------------------------------------
void FRandom::Initialize(uint64 Seed)
{
	m_aState[0] = SplitMix64(Seed);
	m_aState[1] = SplitMix64(Seed);
	m_aState[2] = SplitMix64(Seed);
	m_aState[3] = SplitMix64(Seed);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	Initialize 256-bit state from two seeds
// ----------------------------------------------------------------
void FRandom::Initialize(uint64 Seed0, uint64 Seed1)
{
	m_aState[0] = SplitMix64(Seed0);
	m_aState[1] = SplitMix64(Seed0);
	m_aState[2] = SplitMix64(Seed1);
	m_aState[3] = SplitMix64(Seed1);
}

// ----------------------------------------------------------------
// Function:	Next
// Description:	Generate next 64-bit random value
// ----------------------------------------------------------------
uint64 FRandom::Next()
{
	const uint64 Result = RotateLeft(m_aState[0] + m_aState[3], 23) + m_aState[0];
	const uint64 T = m_aState[1] << 17;

	m_aState[2] ^= m_aState[0];
	m_aState[3] ^= m_aState[1];
	m_aState[1] ^= m_aState[2];
	m_aState[0] ^= m_aState[3];

	m_aState[2] ^= T;
	m_aState[3] = RotateLeft(m_aState[3], 45);

	return Result;
}
