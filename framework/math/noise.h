// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: noise.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_NOISE_H
#define FRAMEWORK_NOISE_H

#include <framework/base/base.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPerlinNoise
// Description: Improved Perlin Noise
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPerlinNoise
{
	enum
	{
		TURBULENCE_DEFUALT_OCTAVES = 6
	};

	static uint8 ms_lPermutations[512];

	static fp32 Fade(fp32 _t);
	static fp32 Lerp(fp32 _t, fp32 _a, fp32 _b);
	static fp32 Grad(int _Hash, fp32 _x, fp32 _y, fp32 _z);

public:
	static fp32 Noise1(fp32 _x);
	static fp32 Noise2(fp32 _x, fp32 _y);
	static fp32 Noise3(fp32 _x, fp32 _y, fp32 _z);

	static fp32 Turbulence1(fp32 _x, int _nOctaves = TURBULENCE_DEFUALT_OCTAVES);
	static fp32 Turbulence2(fp32 _x, fp32 _y, int _nOctaves = TURBULENCE_DEFUALT_OCTAVES);
	static fp32 Turbulence3(fp32 _x, fp32 _y, fp32 _z, int _nOctaves = TURBULENCE_DEFUALT_OCTAVES);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FSimplexNoise
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FSimplexNoise
{
};

#endif
