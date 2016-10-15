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
	void Initialize(int SampleRate, fp32 Time);

	F_FORCEINLINE void Run(fp32 Input, fp32& rState) const
	{
		Input = FMath::Abs(Input);
		rState = Input + m_Decay * (rState - Input);
	}

private:
	fp32 m_Decay;
};
