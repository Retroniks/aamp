// ----------------------------------------------------------------
// File: envelopefollower.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include "envelopefollower.h"

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FEnvelopeFollower::Initialize(int SampleRate, float32 AttackTime, float32 ReleaseTime)
{
	F_ASSERT(SampleRate > 0);
	m_AttackCoeff = FMath::Exp(-1.0f / (FMax(AttackTime, 1e-5f) * float32(SampleRate)));
	m_ReleaseCoeff = FMath::Exp(-1.0f / (FMax(ReleaseTime, 1e-5f) * float32(SampleRate)));
}
