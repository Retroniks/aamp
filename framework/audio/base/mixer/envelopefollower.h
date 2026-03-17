// ----------------------------------------------------------------
// File: envelopefollower.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FEnvelopeFollower
// Description: N/A
// ----------------------------------------------------------------
class FEnvelopeFollower
{
public:
	// Initialize envelope follower with the specified sample rate and attack/release times in seconds
	void Initialize(int SampleRate, fp32 AttackTime, fp32 ReleaseTime);
	// Run envelope follower for a single sample
	F_INLINE void Run(fp32 Input, fp32& rState) const
	{
		const auto Diff = rState - Input;
		const auto Coeff = Diff >= 0.0f ? m_ReleaseCoeff : m_AttackCoeff;
		rState = Input + Coeff * Diff;
	}

private:
	fp32 m_AttackCoeff = 0.0f;
	fp32 m_ReleaseCoeff = 0.0f;
};
