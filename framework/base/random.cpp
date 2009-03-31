// ----------------------------------------------------------------
// File: random.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "libc.h"
#include "system.h"
#include "random.h"

using namespace NFramework;

namespace NFramework
{
	CRandom Randomizer;
}

namespace
{
	uint32 	hiBit(uint32 u)							{ return u & 0x80000000UL; }
	uint32 	loBit(uint32 u)							{ return u & 0x00000001UL; }
	uint32 	loBits(uint32 u)						{ return u & 0x7fffffffUL; }
	uint32 	mixBits(uint32 u, uint32 v)				{ return hiBit(u) | loBits(v); }
	uint32 	twist(uint32 m, uint32 s0, uint32 s1)	{ return m ^ (mixBits(s0,s1)>>1) ^ (uint32(-int32(loBit(s1))) & 0x9908b0dfUL); }
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CRandom::CRandom(uint32 OneSeed)
{
	Seed(OneSeed);
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CRandom::CRandom()
{
	Seed();
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp32 CRandom::RandomFP32()
{
	return fp32(RandomInt32()) * (1.0f/4294967295.0f);
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp32 CRandom::RandomFP32(fp32 n)
{
	return RandomFP32() * n;
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp32 CRandom::RandomFP32Exc()
{
	return fp32(RandomInt32()) * (1.0f/4294967296.0f);
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp32 CRandom::RandomFP32Exc(fp32 n)
{
	return RandomFP32Exc() * n;
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp32 CRandom::RandomFP32DblExc()
{
	return (fp32(RandomInt32()) + 0.5f) * (1.0f/4294967296.0f);
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp32 CRandom::RandomFP32DblExc(fp32 n)
{
	return RandomFP32DblExc() * n;
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
fp64 CRandom::RandomFP53()
{
	uint32 a = RandomInt32() >> 5, b = RandomInt32() >> 6;
	return ( a * 67108864.0 + b ) * (1.0/9007199254740992.0);  // by Isaku Wada
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
uint32 CRandom::RandomInt32()
{
	// Pull a 32-bit integer from the generator m_pState
	// Every other access function simply transforms the numbers extracted here
	
	if (m_Left == 0)
		Reload();

	m_Left--;
		
	register uint32 s1;
	s1 = *m_pNext++;
	s1 ^= (s1 >> 11);
	s1 ^= (s1 <<  7) & 0x9d2c5680UL;
	s1 ^= (s1 << 15) & 0xefc60000UL;
	return ( s1 ^ (s1 >> 18) );
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
uint32 CRandom::RandomInt32(uint32 n)
{
	// Find which bits are used in n
	// Optimized by Magnus Jonsson (magnus@smartelectronix.com)
	uint32 used = n;
	used |= used >> 1;
	used |= used >> 2;
	used |= used >> 4;
	used |= used >> 8;
	used |= used >> 16;
	
	// Draw numbers until one is found in [0,n]
	uint32 i;
	do
		i = RandomInt32() & used;  // toss unused bits to shorten search
	while( i > n );
	return i;
}


// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
void CRandom::Seed(uint32 OneSeed)
{
	// Seed the generator with a simple uint32
	Initialize(OneSeed);
	Reload();
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
void CRandom::Seed()
{
	Seed((int32)GetLocalTime());
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
void CRandom::Initialize(uint32 seed)
{
	// Initialize generator m_pState with seed
	// See Knuth TAOCP Vol 2, 3rd Ed, p.106 for multiplier.
	// In previous versions, most significant bits (MSBs) of the seed affect
	// only MSBs of the m_pState array.  Modified 9 Jan 2002 by Makoto Matsumoto.
	register uint32 *s = m_pState;
	register uint32 *r = m_pState;
	register int i = 1;
	*s++ = seed & 0xffffffffUL;
	for( ; i < N; ++i )
	{
		*s++ = ( 1812433253UL * ( *r ^ (*r >> 30) ) + i ) & 0xffffffffUL;
		r++;
	}
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
void CRandom::Reload()
{
	// Generate N new values in m_pState
	// Made clearer and faster by Matthew Bellew (matthew.bellew@home.com)
	register uint32 *p = m_pState;
	register int i;
	for( i = N - M; i--; ++p )
		*p = twist( p[M], p[0], p[1] );
	for( i = M; --i; ++p )
		*p = twist( p[M-N], p[0], p[1] );
	*p = twist( p[M-N], p[0], m_pState[0] );

	m_Left = N, m_pNext = m_pState;
}
