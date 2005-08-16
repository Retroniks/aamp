// ----------------------------------------------------------------
// File: utils.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/vector2.h>
#include "utils.h"

void NFramework::ComputeVolumeAndPan(const vec3 &_SoundSourcePos, const vec3 &_EarPos, const vec3 &_ViewVector, uint8 &_rVolume, int8 &_rPanning)
{
	vec3 v = _SoundSourcePos - _EarPos;

	int32 Range = 256;
	int32 Distance = 128 * (int)v.Length() / Range;

	_rVolume = Clamp(128 - Distance, 0, 128);

	// Panning
	vec2 a(-_ViewVector.z, _ViewVector.x);
	vec2 b(v.x, v.z);

	a.Normalize();
	b.Normalize();

	_rPanning = Clamp(64 * a.Dot(b), -64, 64);
}
