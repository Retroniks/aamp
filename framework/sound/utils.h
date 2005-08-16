// ----------------------------------------------------------------
// File: utils.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_SOUND_UTILS_
#define _FRAMEWORK_SOUND_UTILS_

#include <framework/math/vector3.h>

namespace NFramework
{
	void ComputeVolumeAndPan(const vec3 &_SoundSourcePos, const vec3 &_EarPos, const vec3 &_ViewVector, uint8 &_rVolume, int8 &_rPanning);
}

#endif
