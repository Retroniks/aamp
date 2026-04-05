// ----------------------------------------------------------------
// File: envelope.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include "envelope.h"

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FEnvelope::Initialize(int SampleRate, float32 Time)
{
	F_ASSERT(SampleRate > 0);

	// Calculate per sample decay
	// Rises to 94% of in value over the specified duration. chosen to fairly match the ps3 multistream compressor
	Time = FMax(Time, 1e-5f);
	Decay = FMath::Pow(0.06f, (1.0f / (Time * SampleRate)));
	Decay128 = v128::Scalar(Decay);
}
