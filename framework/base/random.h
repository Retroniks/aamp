// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: random.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RANDOM
#define FRAMEWORK_RANDOM

#include "base.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRandom
// Description: Mersenne-Twister Randomizer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRandom
{
	enum
	{
		M = 397,							// period parameter
		N = 624,							// length of state vector
		SAVE = N + 1						// length of array for save()
	};

public:
	FRandom(uint32 Seed);					// initialize with a simple uint32
	FRandom();								// auto-initialize with time

	// Access to 32-bit random numbers
	fp32	RandomFP32();					// real number in [0,1]
	fp32	RandomFP32(fp32 n);				// real number in [0,n]
	fp32	RandomFP32Exc();				// real number in [0,1)
	fp32	RandomFP32Exc(fp32 n);			// real number in [0,n)
	fp32	RandomFP32DblExc();				// real number in (0,1)
	fp32	RandomFP32DblExc(fp32 n);		// real number in (0,n)
	uint32	RandomInt32();					// integer in [0,2^32-1]
	uint32	RandomInt32(uint32 n);			// integer in [0,n] for n < 2^32

	// Access to 53-bit random numbers (capacity of IEEE double precision)
	fp64	RandomFP53();					// real number in [0,1)

	// Re-seeding functions with same behavior as initializers
	void	Seed(uint32);
	void	Seed();

	static FRandom ms_Global;

private:
	void 	Initialize(uint32 oneSeed);
	void 	Reload();

	uint32 	m_pState[N];					// internal state
	uint32*	m_pNext;						// next value to get from state
	int		m_Left;							// number of values left before reload needed
};

F_FORCEINLINE fp32 FRandomFP32() { return FRandom::ms_Global.RandomFP32(); }

#endif
