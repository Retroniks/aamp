// ----------------------------------------------------------------
// File: random.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FRandom
// Description:	Xoshiro256++ Random Number Generator
//				High-quality, fast PRNG with 256-bit state
// ----------------------------------------------------------------
class FRandom
{
public:
	enum class LSeed
	{
		DEFAULT,	// Default seed (fixed value)
		RANDOM,		// Random seed based on local time and thread id
	};

	// Construct with default seed
	FRandom(LSeed SeedType = LSeed::DEFAULT);
	// Construct with a 64-bit seed
	FRandom(uint64 Seed);

	// Seed the generator with a 64-bit value
	void Seed(uint64 Seed);
	// Generate a random seed based on clock and thread id
	void SeedRandom();

	// Jump ahead 2^128 calls (for parallel streams)
	void Jump();
	// Jump ahead 2^192 calls
	void LongJump();

	// Generate random float32 in [0, 1]
	float32 RandomFloat32();
	// Generate random float32 in [Min, Max]
	float32 RandomFloat32(float32 Min, float32 Max);
	// Generate random float32 in [0, 1)
	float32 RandomFloat32Exc();
	// Generate random float32 in [Min, Max)
	float32 RandomFloat32Exc(float32 Min, float32 Max);
	// Generate random float32 in (0, 1)
	float32 RandomFloat32DblExc();
	// Generate random float32 in (Min, Max)
	float32 RandomFloat32DblExc(float32 Min, float32 Max);

	// Generate random float64 in [0, 1]
	float64 RandomFloat64();
	// Generate random float64 in [Min, Max]
	float64 RandomFloat64(float64 Min, float64 Max);
	// Generate random float64 in [0, 1)
	float64 RandomFloat64Exc();
	// Generate random float64 in [Min, Max)
	float64 RandomFloat64Exc(float64 Min, float64 Max);
	// Generate random float64 in (0, 1)
	float64 RandomFloat64DblExc();
	// Generate random float64 in (Min, Max)
	float64 RandomFloat64DblExc(float64 Min, float64 Max);

	// Generate random 32-bit signed integer
	int32 RandomInt32();
	// Generate random 32-bit unsigned integer
	uint32 RandomUInt32();
	// Generate random 64-bit signed integer
	int64 RandomInt64();
	// Generate random 64-bit unsigned integer
	uint64 RandomUInt64();

	// Generate random int32 in [Min, Max]
	int32 RandomInt32(int32 Min, int32 Max);
	// Generate random uint32 in [Min, Max]
	uint32 RandomUInt32(uint32 Min, uint32 Max);
	// Generate random int64 in [Min, Max]
	int64 RandomInt64(int64 Min, int64 Max);
	// Generate random uint64 in [Min, Max]
	uint64 RandomUInt64(uint64 Min, uint64 Max);

	// Global instance
	static thread_local FRandom ms_Global;

private:
	// Rotate bits left by K positions
	static constexpr uint64 RotateLeft(uint64 X, int K);
	// Initialize 256-bit state from seed
	void Initialize(uint64 Seed);
	// Initialize 256-bit state from two seeds
	void Initialize(uint64 Seed0, uint64 Seed1);
	// Generate next 64-bit random value
	uint64 Next();

	// 256-bit state
	uint64 m_aState[4];
};

// Global convenience functions
static inline float32 FRandomFloat32() { return FRandom::ms_Global.RandomFloat32(); }
static inline uint32 FRandomUInt32() { return FRandom::ms_Global.RandomUInt32(); }
static inline uint64 FRandomUInt64() { return FRandom::ms_Global.RandomUInt64(); }
