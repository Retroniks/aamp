// ----------------------------------------------------------------
// File: envelopefollower.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include "envelopefollower.h"

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void FEnvelopeFollower::Initialize(int SampleRate, fp32 Time)
{
	F_ASSERT(SampleRate > 0);
	m_Decay = FMath::Exp(-1.0f / (FMax(Time, 1e-5f) * (fp32)SampleRate));
}
