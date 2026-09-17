// ----------------------------------------------------------------
// File: noise.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FPerlinNoise
// Description:	Improved Perlin Noise
// ----------------------------------------------------------------
class FPerlinNoise
{
	enum
	{
		TURBULENCE_DEFUALT_OCTAVES = 6
	};

public:
	// 1-dimensional perlin noise
	static float32 Noise1(float32 x);
	// 2-dimensional perlin noise
	static float32 Noise2(float32 x, float32 y);
	// 3-dimensional perlin noise
	static float32 Noise3(float32 x, float32 y, float32 z);

	// 1-dimensional turbulence (noise sum at difference octaves)
	static float32 Turbulence1(float32 x, int nOctaves = TURBULENCE_DEFUALT_OCTAVES);
	// 2-dimensional turbulence (noise sum at difference octaves)
	static float32 Turbulence2(float32 x, float32 y, int nOctaves = TURBULENCE_DEFUALT_OCTAVES);
	// 3-dimensional turbulence (noise sum at difference octaves)
	static float32 Turbulence3(float32 x, float32 y, float32 z, int nOctaves = TURBULENCE_DEFUALT_OCTAVES);

private:
	static uint8 ms_lPermutations[512];

	static float32 Fade(float32 t);
	static float32 Lerp(float32 t, float32 a, float32 b);
	static float32 Grad(int Hash, float32 x, float32 y, float32 z);
};

// ----------------------------------------------------------------
// Class:		FSimplexNoise
// Description:	N/A
// ----------------------------------------------------------------
class FSimplexNoise
{
};
