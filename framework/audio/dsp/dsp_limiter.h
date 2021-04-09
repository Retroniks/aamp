// ----------------------------------------------------------------
// File: dsp_limiter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/dsp.h>
#include "envelope.h"

// ----------------------------------------------------------------
// Class:		FMixerDSP_Limiter
// Description: N/A
// ----------------------------------------------------------------
class F_ALIGN(16) FMixerDSP_Limiter : public FMixerDSP
{
public:
	FMixerDSP_Limiter(fp32 ThresholddB, fp32 ReleaseTime);

	// Returns the last level (used for debug purpuses only)
	fp32 GetLevel() const { return m_LastLevel; }
	// Returns the linear threshold
	fp32 GetThreshold() const { return m_Threshold; }
	// Returns the last calculated compression
	fp32 GetGainReduction() const { return m_LastGainReduction; }

	// Reset
	virtual void Reset(const FAudioMixInfo&);
	// Process buffer
	virtual void Process(const FAudioMixInfo&);

private:
	void ProcessAny(fp32* pBuffer, int NumSamples, int NumChannels);

	// Run envelopes and returns a linear gain reduction
	F_INLINE fp32 RunEnvelopes( fp32 level );
	F_INLINE v128 RunEnvelopes( v128 levels, v128 & envelopeState );

private:
	FEnvelope m_ReleaseEnvelope;

	fp32 m_Threshold;					// threshold (linear)
	fp32 m_ReleaseTime;					// release time in seconds
	fp32 m_EnvelopeState;				// over-threshold envelope state (linear)

	fp32 m_LastLevel = 0.0f;			// for debug use
	fp32 m_LastGainReduction = 1.0f;	// last calculated compression
};

// ----------------------------------------------------------------
// Class:		FMixerDSP_LimiterApply
// Description: N/A
// ----------------------------------------------------------------
class FMixerDSP_LimiterApply : public FMixerDSP
{
public:
	FMixerDSP_LimiterApply(const FMixerDSP_Limiter* pLimiter) : m_pLimiter(pLimiter) { }

	// Reset
	virtual void Reset(const FAudioMixInfo&);
	// Process buffer
	virtual void Process(const FAudioMixInfo&);

private:
	const FMixerDSP_Limiter* m_pLimiter;
};

// ----------------------------------------------------------------
// Function:	RunEnvelopes
// Description: N/A
// ----------------------------------------------------------------
fp32 FMixerDSP_Limiter::RunEnvelopes(fp32 Level)
{
	fp32 Peak = FMax(m_Threshold, Level);
	fp32 ReleaseState = m_EnvelopeState;

	m_ReleaseEnvelope.Run(Peak, ReleaseState);
	m_EnvelopeState = Peak >= m_EnvelopeState ? Peak : ReleaseState;

	// transfer function
	fp32 GainReduction = m_Threshold / m_EnvelopeState;
	return GainReduction;
}
/*
// ----------------------------------------------------------------
// Function:	RunEnvelopes
// Description: N/A
// ----------------------------------------------------------------
v128 FMixerDSP_Limiter::RunEnvelopes( v128 levels, v128 & envelopeState ) {
	const v128 threshold_v128 = VLdScalarf( threshold );
	v128 peaks = VMaxf( threshold_v128, levels );

	// run evelopes four times
	v128 envelopeOutput[4];
	v128 envelopeInput[4] = {
		VSplatX(peaks),
		VSplatY(peaks),
		VSplatZ(peaks),
		VSplatW(peaks)
	};

	for ( int i = 0; i < 4; i++ ) {
		v128 releaseState = envelopeState;
		v128 mask = VCmpGT( envelopeInput[i], envelopeState );

		releaseEnvelope.Run( envelopeInput[i], releaseState );
		envelopeOutput[i] = envelopeState = VSel( mask, envelopeInput[i], releaseState );
	}

	v128 envelopeOutput_xzxz = VMrgXY( envelopeOutput[0], envelopeOutput[2] );
	v128 envelopeOutput_ywyw = VMrgXY( envelopeOutput[1], envelopeOutput[3] );
	v128 envelopeOutput_xyzw = VMrgXY( envelopeOutput_xzxz, envelopeOutput_ywyw );

	// transfer function
	v128 gainReduction = VDivf( threshold_v128, envelopeOutput_xyzw );

	return gainReduction;
}
*/