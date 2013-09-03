// ----------------------------------------------------------------
// File: noise.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FPerlinNoise
// Description: Improved Perlin Noise
// ----------------------------------------------------------------
class FPerlinNoise
{
	enum
	{
		TURBULENCE_DEFUALT_OCTAVES = 6
	};

public:
	// 1-dimensional perlin noise
	static fp32 Noise1(fp32 x);
	// 2-dimensional perlin noise
	static fp32 Noise2(fp32 x, fp32 y);
	// 3-dimensional perlin noise
	static fp32 Noise3(fp32 x, fp32 y, fp32 z);

	// 1-dimensional turbulence (noise sum at difference octaves) 
	static fp32 Turbulence1(fp32 x, int nOctaves = TURBULENCE_DEFUALT_OCTAVES);
	// 2-dimensional turbulence (noise sum at difference octaves) 
	static fp32 Turbulence2(fp32 x, fp32 y, int nOctaves = TURBULENCE_DEFUALT_OCTAVES);
	// 3-dimensional turbulence (noise sum at difference octaves) 
	static fp32 Turbulence3(fp32 x, fp32 y, fp32 z, int nOctaves = TURBULENCE_DEFUALT_OCTAVES);

private:
	static uint8 ms_lPermutations[512];

	static fp32 Fade(fp32 t);
	static fp32 Lerp(fp32 t, fp32 a, fp32 b);
	static fp32 Grad(int Hash, fp32 x, fp32 y, fp32 z);
};

// ----------------------------------------------------------------
// Class:		FSimplexNoise
// Description: N/A
// ----------------------------------------------------------------
class FSimplexNoise
{
};
