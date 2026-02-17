// ----------------------------------------------------------------
// File: dsp_limiter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>
#include "envelope.h"

// ----------------------------------------------------------------
// Class:		FMixerDSP_Limiter
// Description:	Brickwall limiter with instant attack and
//				configurable release. Uses peak-linked detection
//				across all channels. Includes SIMD specializations
//				for stereo (2.0), 5.1, and 7.1 interleaved formats.
// ----------------------------------------------------------------
class alignas(16) FMixerDSP_Limiter : public FMixerDSP
{
public:
	FMixerDSP_Limiter(float32 ThresholddB, float32 ReleaseTime);

	// Returns the last level (used for debug purposes only)
	float32 GetLevel() const { return m_LastLevel; }
	// Returns the linear threshold
	float32 GetThreshold() const { return m_Threshold; }
	// Returns the last calculated gain reduction
	float32 GetGainReduction() const { return m_LastGainReduction; }

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	void ProcessAny(float32* pBuffer, int nSamples, int nChannels);
	void ProcessStereo(float32* pBuffer, int nSamples);
	void Process6(float32* pBuffer, int nSamples);
	void Process8(float32* pBuffer, int nSamples);

	// Run envelope and return a linear gain reduction (scalar)
	F_INLINE float32 RunEnvelopes(float32 Level);
	// Run envelope 4 times and return 4 gain reductions (SIMD)
	F_INLINE v128 RunEnvelopes4(v128 Levels, v128& rEnvelopeState);

private:
	FEnvelope m_ReleaseEnvelope;

	float32 m_Threshold;				// threshold (linear)
	float32 m_ReleaseTime;				// release time in seconds
	float32 m_EnvelopeState;			// over-threshold envelope state (linear)

	float32 m_LastLevel = 0.0f;			// for debug use
	float32 m_LastGainReduction = 1.0f;	// last calculated gain reduction
};

// ----------------------------------------------------------------
// Class:		FMixerDSP_LimiterApply
// Description:	Applies the gain reduction computed by an
//				FMixerDSP_Limiter to a separate bus. Useful for
//				sidechain limiting where detection and gain
//				application happen on different signal paths.
// ----------------------------------------------------------------
class FMixerDSP_LimiterApply : public FMixerDSP
{
public:
	FMixerDSP_LimiterApply(const FMixerDSP_Limiter* pLimiter) : m_pLimiter(pLimiter) { }

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	const FMixerDSP_Limiter* m_pLimiter;
};

// ----------------------------------------------------------------
// Function:	RunEnvelopes
// Description:	Scalar envelope follower. Instant attack (jump to
//				peak if above threshold), exponential release.
//				Returns gain reduction as threshold/envelope.
// ----------------------------------------------------------------
float32 FMixerDSP_Limiter::RunEnvelopes(float32 Level)
{
	const float32 Peak = FMax(m_Threshold, Level);
	float32 ReleaseState = m_EnvelopeState;

	m_ReleaseEnvelope.Run(Peak, ReleaseState);
	m_EnvelopeState = Peak >= m_EnvelopeState ? Peak : ReleaseState;

	return m_Threshold / m_EnvelopeState;
}

// ----------------------------------------------------------------
// Function:	RunEnvelopes4
// Description:	Processes 4 sequential frames through the envelope
//				follower with instant attack and smooth release.
//				Each step depends on the previous state, so they
//				are run serially. Returns 4 gain reduction values.
// ----------------------------------------------------------------
v128 FMixerDSP_Limiter::RunEnvelopes4(v128 Levels, v128& rEnvelopeState)
{
	const v128 vThreshold = v128::Scalar(m_Threshold);
	const v128 vPeaks = v128::Max(vThreshold, Levels);

	// Unroll 4 steps with instant-attack logic at each step
	// Step 0
	v128 vPeak = v128::Splat<0>(vPeaks);
	v128 vReleaseState = rEnvelopeState;
	m_ReleaseEnvelope.Run(vPeak, vReleaseState);
	v128 vMask = v128::CompareGE(vPeak, rEnvelopeState);
	rEnvelopeState = v128::Select(vReleaseState, vPeak, vMask);
	const v128 vEnv0 = rEnvelopeState;

	// Step 1
	vPeak = v128::Splat<1>(vPeaks);
	vReleaseState = rEnvelopeState;
	m_ReleaseEnvelope.Run(vPeak, vReleaseState);
	vMask = v128::CompareGE(vPeak, rEnvelopeState);
	rEnvelopeState = v128::Select(vReleaseState, vPeak, vMask);
	const v128 vEnv1 = rEnvelopeState;

	// Step 2
	vPeak = v128::Splat<2>(vPeaks);
	vReleaseState = rEnvelopeState;
	m_ReleaseEnvelope.Run(vPeak, vReleaseState);
	vMask = v128::CompareGE(vPeak, rEnvelopeState);
	rEnvelopeState = v128::Select(vReleaseState, vPeak, vMask);
	const v128 vEnv2 = rEnvelopeState;

	// Step 3
	vPeak = v128::Splat<3>(vPeaks);
	vReleaseState = rEnvelopeState;
	m_ReleaseEnvelope.Run(vPeak, vReleaseState);
	vMask = v128::CompareGE(vPeak, rEnvelopeState);
	rEnvelopeState = v128::Select(vReleaseState, vPeak, vMask);
	const v128 vEnv3 = rEnvelopeState;

	// Pack envelope outputs: [env0, env1, env2, env3]
	const v128 v01 = v128::MergeLow(vEnv0, vEnv1);					// [e0, e1, e0, e1]
	const v128 v23 = v128::MergeLow(vEnv2, vEnv3);					// [e2, e3, e2, e3]
	const v128 vEnvelope = v128::Shuffle2<0, 1, 0, 1>(v01, v23);	// [e0, e1, e2, e3]

	return v128::Div(vThreshold, vEnvelope);
}
