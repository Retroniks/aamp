// ----------------------------------------------------------------
// File: math.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cmath>
#include <cstdlib>
#include "math.h"

// ----------------------------------------------------------------
// Function:	CeilPowerOfTwo
// Description: N/A
// ----------------------------------------------------------------
uint32 FMath::CeilPowerOfTwo(uint32 x)
{
	x--;
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	x++;
	return x;
}

// ----------------------------------------------------------------
// Function:	FMath::Log10
// Description: N/A
// ----------------------------------------------------------------
uint32 FMath::Log10(uint32 x)
{
	static const int8 aGuess[33] =
	{
		0, 0, 0, 0, 1, 1, 1, 2, 2, 2,
		3, 3, 3, 3, 4, 4, 4, 5, 5, 5,
		6, 6, 6, 6, 7, 7, 7, 8, 8, 8,
		9, 9, 9
	};
	static const uint32 aPowersOf10[] =
	{
		1, 10, 100, 1000, 10000, 100000,
		1000000, 10000000, 100000000, 1000000000,
	};
	const uint32 y = aGuess[FBitScanReverse32(x) + 1];
	return y + (x >= aPowersOf10[y]) - 1;
}
