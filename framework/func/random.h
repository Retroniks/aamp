// ----------------------------------------------------------------
// File: random.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_RANDOM
#define FRAMEWORK_RANDOM

#include <foo/base/base.h>

namespace NFramework
{
	//
	// Mersenne Twister Random Algorithm
	//
	class CRandom
	{
		enum
		{
			M = 397,							// period parameter
			N = 624,							// length of state vector
			SAVE = N + 1						// length of array for save()
		};

	public:
		CRandom(uint32);						// initialize with a simple uint32
		CRandom();								// auto-initialize with time

		// Access to 32-bit random numbers
		fp32	RandomFP32();					// real number in [0,1]
		fp32	RandomFP32(fp32 n);				// real number in [0,n]
		fp32	RandomFP32Exc();				// real number in [0,1)
		fp32	RandomFP32Exc(fp32 n);			// real number in [0,n)
		fp32	RandomFP32DblExc();				// real number in (0,1)
		fp32	RandomFP32DblExc(fp32 n);		// real number in (0,n)
		uint32	RandomINT32();					// integer in [0,2^32-1]
		uint32	RandomINT32(uint32 n);			// integer in [0,n] for n < 2^32

		// Access to 53-bit random numbers (capacity of IEEE double precision)
		fp64	RandomFP53();					// real number in [0,1)

		// Re-seeding functions with same behavior as initializers
		void	Seed(uint32);
		void	Seed();

	private:
		void 	Initialize(uint32 oneSeed);
		void 	Reload();

		uint32 	hiBit(uint32 u)																const	{ return u & 0x80000000UL; }
		uint32 	loBit(uint32 u)																const	{ return u & 0x00000001UL; }
		uint32 	loBits(uint32 u)															const	{ return u & 0x7fffffffUL; }
		uint32 	mixBits(uint32 u, uint32 v)													const	{ return hiBit(u) | loBits(v); }
		uint32 	twist(uint32 m, uint32 s0, uint32 s1)										const	{ return m ^ (mixBits(s0,s1)>>1) ^ (-loBit(s1) & 0x9908b0dfUL); }

		uint32 	m_aState[N];					// internal state
		uint32*	m_pNext;						// next value to get from state
		int		m_Left;							// number of values left before reload needed
	};
}

#endif
