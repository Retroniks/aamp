// ----------------------------------------------------------------
// File: noise.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include "noise.h"

uint8 FPerlinNoise::ms_lPermutations[512] =
{
	151,160,137,91,90,15, 131,13,201,95,96,53,194,233,7,225,140,36,103,30,69,142,8,99,37,240,
	21,10,23,190,6,148,247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,57,177,33,88,237,
	149,56,87,174,20,125,136,171,168,68,175,74,165,71,134,139,48,27,166,77,146,158,231,83,111,
	229,122,60,211,133,230,220,105,92,41,55,46,245,40,244,102,143,54,65,25,63,161,1,216,80,73,
	209,76,132,187,208,89,18,169,200,196,135,130,116,188,159,86,164,100,109,198,173,186,3,64,52,
	217,226,250,124,123,5,202,38,147,118,126,255,82,85,212,207,206,59,227,47,16,58,17,182,189,28,
	42,223,183,170,213,119,248,152,2,44,154,163,70,221,153,101,155,167,43,172,9,129,22,39,253,19,
	98,108,110,79,113,224,232,178,185,112,104,218,246,97,228,251,34,242,193,238,210,144,12,191,
	179,162,241,81,51,145,235,249,14,239,107,49,192,214,31,181,199,106,157,184,84,204,176,115,121,
	50,45,127,4,150,254,138,236,205,93,222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180,

	151,160,137,91,90,15, 131,13,201,95,96,53,194,233,7,225,140,36,103,30,69,142,8,99,37,240,
	21,10,23,190,6,148,247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,57,177,33,88,237,
	149,56,87,174,20,125,136,171,168,68,175,74,165,71,134,139,48,27,166,77,146,158,231,83,111,
	229,122,60,211,133,230,220,105,92,41,55,46,245,40,244,102,143,54,65,25,63,161,1,216,80,73,
	209,76,132,187,208,89,18,169,200,196,135,130,116,188,159,86,164,100,109,198,173,186,3,64,52,
	217,226,250,124,123,5,202,38,147,118,126,255,82,85,212,207,206,59,227,47,16,58,17,182,189,28,
	42,223,183,170,213,119,248,152,2,44,154,163,70,221,153,101,155,167,43,172,9,129,22,39,253,19,
	98,108,110,79,113,224,232,178,185,112,104,218,246,97,228,251,34,242,193,238,210,144,12,191,
	179,162,241,81,51,145,235,249,14,239,107,49,192,214,31,181,199,106,157,184,84,204,176,115,121,
	50,45,127,4,150,254,138,236,205,93,222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180
};

float32 FPerlinNoise::Noise1(float32 x)
{
	return Noise3(x, 0, 0);
}

float32 FPerlinNoise::Noise2(float32 x, float32 y)
{
	return Noise3(x, y, 0);
}

float32 FPerlinNoise::Noise3(float32 x, float32 y, float32 z)
{
	x = FMath::Abs(x);
	y = FMath::Abs(y);
	z = FMath::Abs(z);

	int X = (int)FMath::Floor(x) & 255;										/* FIND UNIT CUBE THAT */
	int Y = (int)FMath::Floor(y) & 255;										/* CONTAINS POINT.     */
	int Z = (int)FMath::Floor(z) & 255;
	x -= FMath::Floor(x);													/* FIND RELATIVE X,Y,Z */
	y -= FMath::Floor(y);													/* OF POINT IN CUBE.   */
	z -= FMath::Floor(z);
	float32 u = Fade(x);														/* COMPUTE FADE CURVES */
	float32 v = Fade(y);														/* FOR EACH OF X,Y,Z.  */
	float32 w = Fade(z);
	int A = ms_lPermutations[X]+Y;
	int AA = ms_lPermutations[A]+Z;
	int AB = ms_lPermutations[A+1]+Z;										/* HASH COORDINATES OF */
	int B = ms_lPermutations[X+1]+Y;
	int BA = ms_lPermutations[B]+Z;
	int BB = ms_lPermutations[B+1]+Z;										/* THE 8 CUBE CORNERS, */

	return Lerp(w,Lerp(v,Lerp(u, Grad(ms_lPermutations[AA  ], x, y, z),		/* AND ADD */
		Grad(ms_lPermutations[BA  ], x-1, y, z)),							/* BLENDED */
		Lerp(u, Grad(ms_lPermutations[AB  ], x, y-1, z),					/* RESULTS */
		Grad(ms_lPermutations[BB  ], x-1, y-1, z))),						/* FROM  8 */
		Lerp(v, Lerp(u, Grad(ms_lPermutations[AA+1], x, y, z-1 ),			/* CORNERS */
		Grad(ms_lPermutations[BA+1], x-1, y, z-1)),							/* OF CUBE */
		Lerp(u, Grad(ms_lPermutations[AB+1], x, y-1, z-1),
		Grad(ms_lPermutations[BB+1], x-1, y-1, z-1))));
}

float32 FPerlinNoise::Turbulence1(float32 x, int nOctaves)
{
	float32 Turbulence = 0.0f;
	float32 OctaveCoeff = 1.0f;

	for (int Octave = 0; Octave < nOctaves; Octave++)
	{
		Turbulence += Noise1(x*OctaveCoeff) / OctaveCoeff;
		OctaveCoeff *= 2.0f;
	}

	return Turbulence;
}

float32 FPerlinNoise::Turbulence2(float32 x, float32 y, int nOctaves)
{
	float32 Turbulence = 0.0f;
	float32 OctaveCoeff = 1.0f;

	for (int Octave = 0; Octave < nOctaves; Octave++)
	{
		Turbulence += Noise2(x*OctaveCoeff, y*OctaveCoeff) / OctaveCoeff;
		OctaveCoeff *= 2.0f;
	}

	return Turbulence;
}

float32 FPerlinNoise::Turbulence3(float32 x, float32 y, float32 z, int nOctaves)
{
	float32 Turbulence = 0.0f;
	float32 OctaveCoeff = 1.0f;

	for (int Octave = 0; Octave < nOctaves; Octave++)
	{
		Turbulence += Noise3(x*OctaveCoeff, y*OctaveCoeff, z*OctaveCoeff) / OctaveCoeff;
		OctaveCoeff *= 2.0f;
	}

	return Turbulence;
}

float32 FPerlinNoise::Fade(float32 t)
{
	return t * t * t * (t * (t * 6 - 15) + 10);
}

float32 FPerlinNoise::Lerp(float32 t, float32 a, float32 b)
{
	return a + t * (b - a);
}

float32 FPerlinNoise::Grad(int Hash, float32 x, float32 y, float32 z)
{
	int h = Hash & 15;														/* CONVERT LO 4 BITS OF HASH CODE */
	float32 u = h < 8 ? x : y;													/* INTO 12 GRADIENT DIRECTIONS.   */
	float32 v = h < 4 ? y : h==12||h==14 ? x : z;
	return ((h&1) == 0 ? u : -u) + ((h&2) == 0 ? v : -v);
}
