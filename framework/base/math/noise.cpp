// ----------------------------------------------------------------
// File: noise.cpp
//
// Copyright (C) Markus Buretorp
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

fp32 FPerlinNoise::Noise1(fp32 _x)
{
	return Noise3(_x, 0, 0);
}

fp32 FPerlinNoise::Noise2(fp32 _x, fp32 _y)
{
	return Noise3(_x, _y, 0);
}

fp32 FPerlinNoise::Noise3(fp32 _x, fp32 _y, fp32 _z) 
{
	_x = FMath::Abs(_x);
	_y = FMath::Abs(_y);
	_z = FMath::Abs(_z);

	int X = (int)FMath::Floor(_x) & 255;									/* FIND UNIT CUBE THAT */
	int Y = (int)FMath::Floor(_y) & 255;									/* CONTAINS POINT.     */
	int Z = (int)FMath::Floor(_z) & 255;
	_x -= FMath::Floor(_x);													/* FIND RELATIVE X,Y,Z */
	_y -= FMath::Floor(_y);													/* OF POINT IN CUBE.   */
	_z -= FMath::Floor(_z);
	fp32 u = Fade(_x);														/* COMPUTE FADE CURVES */
	fp32 v = Fade(_y);														/* FOR EACH OF X,Y,Z.  */
	fp32 w = Fade(_z);
	int A = ms_lPermutations[X]+Y; 
	int AA = ms_lPermutations[A]+Z;
	int AB = ms_lPermutations[A+1]+Z;										/* HASH COORDINATES OF */
	int B = ms_lPermutations[X+1]+Y; 
	int BA = ms_lPermutations[B]+Z; 
	int BB = ms_lPermutations[B+1]+Z;										/* THE 8 CUBE CORNERS, */

	return Lerp(w,Lerp(v,Lerp(u, Grad(ms_lPermutations[AA  ], _x, _y, _z),	/* AND ADD */
		Grad(ms_lPermutations[BA  ], _x-1, _y, _z)),						/* BLENDED */
		Lerp(u, Grad(ms_lPermutations[AB  ], _x, _y-1, _z),					/* RESULTS */
		Grad(ms_lPermutations[BB  ], _x-1, _y-1, _z))),						/* FROM  8 */
		Lerp(v, Lerp(u, Grad(ms_lPermutations[AA+1], _x, _y, _z-1 ),		/* CORNERS */
		Grad(ms_lPermutations[BA+1], _x-1, _y, _z-1)),						/* OF CUBE */
		Lerp(u, Grad(ms_lPermutations[AB+1], _x, _y-1, _z-1),
		Grad(ms_lPermutations[BB+1], _x-1, _y-1, _z-1))));
}

fp32 FPerlinNoise::Turbulence1(fp32 _x, int _nOctaves)
{
	fp32 Turbulence = 0.0f;
	fp32 OctaveCoeff = 1.0f;

	for (int Octave = 0; Octave < _nOctaves; Octave++)
	{
		Turbulence += Noise1(_x*OctaveCoeff) / OctaveCoeff;
		OctaveCoeff *= 2.0f;
	}

	return Turbulence;
}

fp32 FPerlinNoise::Turbulence2(fp32 _x, fp32 _y, int _nOctaves)
{
	fp32 Turbulence = 0.0f;
	fp32 OctaveCoeff = 1.0f;

	for (int Octave = 0; Octave < _nOctaves; Octave++)
	{
		Turbulence += Noise2(_x*OctaveCoeff, _y*OctaveCoeff) / OctaveCoeff;
		OctaveCoeff *= 2.0f;
	}

	return Turbulence;
}

fp32 FPerlinNoise::Turbulence3(fp32 _x, fp32 _y, fp32 _z, int _nOctaves)
{
	fp32 Turbulence = 0.0f;
	fp32 OctaveCoeff = 1.0f;

	for (int Octave = 0; Octave < _nOctaves; Octave++)
	{
		Turbulence += Noise3(_x*OctaveCoeff, _y*OctaveCoeff, _z*OctaveCoeff) / OctaveCoeff;
		OctaveCoeff *= 2.0f;
	}

	return Turbulence;
}

fp32 FPerlinNoise::Fade(fp32 _t)
{
	return _t * _t * _t * (_t * (_t * 6 - 15) + 10);
}

fp32 FPerlinNoise::Lerp(fp32 _t, fp32 _a, fp32 _b)
{
	return _a + _t * (_b - _a);
}

fp32 FPerlinNoise::Grad(int _Hash, fp32 _x, fp32 _y, fp32 _z)
{
	int h = _Hash & 15;														/* CONVERT LO 4 BITS OF HASH CODE */
	fp32 u = h < 8 ? _x : _y;												/* INTO 12 GRADIENT DIRECTIONS.   */
	fp32 v = h < 4 ? _y : h==12||h==14 ? _x : _z;
	return ((h&1) == 0 ? u : -u) + ((h&2) == 0 ? v : -v);
}
