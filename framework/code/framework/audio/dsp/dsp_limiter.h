// ----------------------------------------------------------------
// File: dsp_limiter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>
#include "envelope.h"

// ----------------------------------------------------------------
// Class:		FMixerDSP_Limiter
// Description:	Brickwall limiter with instant attack
// ----------------------------------------------------------------
class FMixerDSP_Limiter : public FMixerDSP
{
public:
	FMixerDSP_Limiter(float32 ThresholddB, float32 ReleaseTime);
	~FMixerDSP_Limiter() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Returns the last level
	float32 GetLevel() const { return m_LastLevel.load(std::memory_order_relaxed); }
	// Returns the linear threshold
	float32 GetThreshold() const { return m_Threshold; }
	// Returns the limiter release time in seconds
	float32 GetReleaseTime() const { return m_ReleaseTime; }
	// Returns the last calculated gain reduction
	float32 GetGainReduction() const { return m_LastGainReduction.load(std::memory_order_relaxed); }

private:
	// Process buffer with any number of channels
	void ProcessAny(float32* pBuffer, int nSamples, int nChannels);
	// Optimized process buffer for 2 channels
	void Process2(float32* pBuffer, int nSamples);
	// Optimized process buffer for 6 channels
	void Process6(float32* pBuffer, int nSamples);
	// Optimized process buffer for 8 channels
	void Process8(float32* pBuffer, int nSamples);

	// Run envelope and return a linear gain reduction (scalar)
	float32 RunEnvelopes(float32 Level);
	// Run envelope 4 times and return 4 gain reductions (SIMD)
	v128 RunEnvelopes4(v128 Levels, v128& rEnvelopeState);

private:
	// Release envelope follower
	FEnvelope m_ReleaseEnvelope;
	// Threshold as a vector (linear)
	v128 m_Threshold128;				
	// Threshold (linear)
	float32 m_Threshold;
	// Release time in seconds
	float32 m_ReleaseTime;
	// Over-threshold envelope state (linear)
	float32 m_EnvelopeState;
	// Last calculated level (mostly for debug)
	std::atomic<float32> m_LastLevel = 0.0f;
	// Last calculated gain reduction (mostly for debug)
	std::atomic<float32> m_LastGainReduction = 1.0f;
};

// ----------------------------------------------------------------
// Function:	RunEnvelopes
// Description:	Scalar envelope follower with instant attack and
//				exponential release
// ----------------------------------------------------------------
F_INLINE float32 FMixerDSP_Limiter::RunEnvelopes(float32 Level)
{
	const float32 Peak = FMax(m_Threshold, Level);
	float32 ReleaseState = m_EnvelopeState;

	m_ReleaseEnvelope.Run(Peak, ReleaseState);
	m_EnvelopeState = Peak >= m_EnvelopeState ? Peak : ReleaseState;

	// Transfer function to get gain reduction
	const float32 GainReduction = m_Threshold / m_EnvelopeState;

	return GainReduction;
}

// ----------------------------------------------------------------
// Function:	RunEnvelopes4
// Description:	Run 4 sequential frames through the envelope follower
// ----------------------------------------------------------------
F_INLINE v128 FMixerDSP_Limiter::RunEnvelopes4(v128 Levels, v128& rEnvelopeState)
{
	const v128 Threshold = m_Threshold128;
	const v128 Peaks = v128::Max(Threshold, Levels);

	// Run envelopes four times
	v128 aEnvelopeOutput[4];
	const v128 aEnvelopeInput[4] = {
		v128::Splat<0>(Peaks),
		v128::Splat<1>(Peaks),
		v128::Splat<2>(Peaks),
		v128::Splat<3>(Peaks)
	};

	for (int i = 0; i < 4; i++)
	{
		const v128 Mask = v128::CompareGE(aEnvelopeInput[i], rEnvelopeState);
		v128 ReleaseState = rEnvelopeState;
		m_ReleaseEnvelope.Run(aEnvelopeInput[i], ReleaseState);
		aEnvelopeOutput[i] = rEnvelopeState = v128::Select(ReleaseState, aEnvelopeInput[i], Mask);
	}

	// Pack envelope outputs
	const v128 EnvelopeOutput_xzxz = v128::InterleaveLow(aEnvelopeOutput[0], aEnvelopeOutput[2]);
	const v128 EnvelopeOutput_ywyw = v128::InterleaveLow(aEnvelopeOutput[1], aEnvelopeOutput[3]);
	const v128 EnvelopeOutput_xyzw = v128::InterleaveLow(EnvelopeOutput_xzxz, EnvelopeOutput_ywyw);

	// Transfer function
	const v128 GainReduction = v128::Div(Threshold, EnvelopeOutput_xyzw);

	return GainReduction;
}
