// ----------------------------------------------------------------
// File: envelopefollower.h
//
// Copyright (C) Markus Buretorp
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
	void Initialize(int SampleRate, fp32 AttackTime, fp32 ReleaseTime);

	F_INLINE void Run(fp32 Input, fp32& rState) const
	{
		const fp32 Diff = rState - Input;
		const fp32 Coeff = Diff >= 0.0f ? m_ReleaseCoeff : m_AttackCoeff;
		rState = Input + Coeff * Diff;
	}

private:
	fp32 m_AttackCoeff = 0.0f;
	fp32 m_ReleaseCoeff = 0.0f;
};
