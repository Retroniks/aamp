// ----------------------------------------------------------------
// File: dsp_compressor.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/dsp.h>
#include "envelope.h"

// ----------------------------------------------------------------
// Struct:		FCompressorParams
// Description: N/A
// ----------------------------------------------------------------
struct FCompressorParams
{
	float32 m_Ratio = 1.0f / 4.0f;				// compression ratio (0 = inf)
	float32 m_ThresholddB = -5.0f;				// threshold (dB)
	float32 m_AttackTime = 0.1f;				// attack time (seconds)
	float32 m_ReleaseTime = 2.0f;				// release time (seconds)
	float32 m_MakeupGain = 1.0f;				// post gain control (linear)
	float32 m_RMSWindow = 5.0f / 1000.0f;		// RMS window (seconds)
	bool m_bUseRMS = false;						// if true use RMS, otherwise use peak
};

// ----------------------------------------------------------------
// Class:		FMixerDSP_Compressor
// Description: Dynamic range compressor with configurable attack
//				and release envelopes. Supports both peak and RMS
//				detection. Includes SIMD specializations for stereo
//				(2.0), 5.1, and 7.1 interleaved formats. When
//				bApply is false, the compressor only calculates
//				gain reduction without applying it to the buffer.
// ----------------------------------------------------------------
class alignas(16) FMixerDSP_Compressor : public FMixerDSP
{
public:
	FMixerDSP_Compressor(const FCompressorParams& Params, bool bApply = true);

	// Returns the last level (used for debug purposes only)
	float32 GetLevel() const { return m_LastLevel; }
	// Returns the linear threshold
	float32 GetThreshold() const { return FAudioUtil::ConvertdB2Linear(m_ThresholddB); }
	// Returns the linear makeup gain
	float32 GetMakeupGain() const { return m_MakeupGain; }
	// Returns the last calculated gain reduction
	float32 GetGainReduction() const { return m_LastGainReduction; }
	// Returns whether the compressor applies the gain reduction
	bool GetApply() const { return m_bApply; }

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	// Scalar fallback for any channel count (peak detection, apply)
	void ProcessAnyPeak(float32* pBuffer, int nSamples, int nChannels);
	// Scalar fallback for any channel count (RMS detection, apply)
	void ProcessAnyRMS(float32* pBuffer, int nSamples, int nChannels);
	// Scalar fallback for any channel count (peak detection, calc-only)
	void ProcessAnyCalcPeak(const float32* pBuffer, int nSamples, int nChannels);
	// Scalar fallback for any channel count (RMS detection, calc-only)
	void ProcessAnyCalcRMS(const float32* pBuffer, int nSamples, int nChannels);

	// SIMD stereo path (peak detection, apply)
	void ProcessStereoPeak(float32* pBuffer, int nSamples);
	// SIMD stereo path (RMS detection, apply)
	void ProcessStereoRMS(float32* pBuffer, int nSamples);
	// SIMD stereo path (peak detection, calc-only)
	void ProcessStereoCalcPeak(const float32* pBuffer, int nSamples);
	// SIMD stereo path (RMS detection, calc-only)
	void ProcessStereoCalcRMS(const float32* pBuffer, int nSamples);

	// SIMD 5.1 path (peak detection, apply)
	void Process6Peak(float32* pBuffer, int nSamples);
	// SIMD 5.1 path (RMS detection, apply)
	void Process6RMS(float32* pBuffer, int nSamples);
	// SIMD 5.1 path (peak detection, calc-only)
	void Process6CalcPeak(const float32* pBuffer, int nSamples);
	// SIMD 5.1 path (RMS detection, calc-only)
	void Process6CalcRMS(const float32* pBuffer, int nSamples);

	// SIMD 7.1 path (peak detection, apply)
	void Process8Peak(float32* pBuffer, int nSamples);
	// SIMD 7.1 path (RMS detection, apply)
	void Process8RMS(float32* pBuffer, int nSamples);
	// SIMD 7.1 path (peak detection, calc-only)
	void Process8CalcPeak(const float32* pBuffer, int nSamples);
	// SIMD 7.1 path (RMS detection, calc-only)
	void Process8CalcRMS(const float32* pBuffer, int nSamples);

	// Run envelopes and return a linear gain reduction (scalar)
	F_INLINE float32 RunEnvelopes(float32 Level);
	// Run envelopes 4 times and return 4 gain reductions (SIMD)
	F_INLINE v128 RunEnvelopes4(v128 Levels, v128& rEnvelopeState);

private:
	static constexpr float32 DC_OFFSET = 1e-15f;

	FEnvelope m_AttackEnvelope;
	FEnvelope m_ReleaseEnvelope;
	FEnvelope m_MeanSquareEnvelope;

	FCompressorParams m_Params;					// stored for Reset

	float32 m_ThresholddB;						// threshold (dB)
	float32 m_MakeupGain;						// post gain control (linear)
	float32 m_MeanSquare;						// mean square level
	float32 m_EnvelopeState;					// over-threshold envelope state (dB)
	float32 m_RatioMinusOne;					// compression ratio minus one
	bool m_bUseRMS;								// use RMS instead of peak
	bool m_bApply;								// apply gain reduction to buffer

	float32 m_LastLevel = 0.0f;					// for debug use
	float32 m_LastGainReduction = 1.0f;			// last calculated gain reduction
};

// ----------------------------------------------------------------
// Class:		FMixerDSP_CompressorApply
// Description: Applies the gain reduction computed by an
//				FMixerDSP_Compressor to a separate bus. Used for
//				sidechain compression where detection and gain
//				application happen on different signal paths.
// ----------------------------------------------------------------
class FMixerDSP_CompressorApply : public FMixerDSP
{
public:
	FMixerDSP_CompressorApply(const FMixerDSP_Compressor* pCompressor) : m_pCompressor(pCompressor) { }

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	const FMixerDSP_Compressor* m_pCompressor;
};

// ----------------------------------------------------------------
// Function:	RunEnvelopes
// Description: Scalar envelope follower for compressor. Converts
//				level to dB, computes over-threshold, runs attack
//				and release envelopes, and returns the resulting
//				linear gain reduction multiplied by makeup gain.
// ----------------------------------------------------------------
float32 FMixerDSP_Compressor::RunEnvelopes(float32 Level)
{
	const float32 LeveldB = FAudioUtil::ConvertLinear2dB(Level + DC_OFFSET);
	float32 OverThresholddB = FMax(0.0f, LeveldB - m_ThresholddB);

	// Run envelopes
	float32 AttackState = m_EnvelopeState;
	float32 ReleaseState = m_EnvelopeState;

	OverThresholddB += DC_OFFSET;

	m_AttackEnvelope.Run(OverThresholddB, AttackState);
	m_ReleaseEnvelope.Run(OverThresholddB, ReleaseState);

	m_EnvelopeState = OverThresholddB >= m_EnvelopeState ? AttackState : ReleaseState;
	m_EnvelopeState -= DC_OFFSET;

	// Transfer function
	const float32 GainReductiondB = m_EnvelopeState * m_RatioMinusOne;
	const float32 GainReduction = FAudioUtil::ConvertdB2Linear(GainReductiondB);

	return GainReduction * m_MakeupGain;
}

// ----------------------------------------------------------------
// Function:	RunEnvelopes4
// Description: Processes 4 sequential frames through the compressor
//				envelope follower with attack and release. Each step
//				depends on the previous state, so they run serially.
//				Returns 4 gain reduction values as a v128.
// ----------------------------------------------------------------
v128 FMixerDSP_Compressor::RunEnvelopes4(v128 Levels, v128& rEnvelopeState)
{
	const v128 vThreshold = v128::Scalar(m_ThresholddB);
	const v128 vMakeupGain = v128::Scalar(m_MakeupGain);
	const v128 vRatioMinusOne = v128::Scalar(m_RatioMinusOne);
	const v128 vDCOffset = v128::Scalar(DC_OFFSET);

	const v128 vLeveldB = FAudioUtil::ConvertLinear2dB(v128::Add(Levels, vDCOffset));
	const v128 vOverThresholddB = v128::Max(v128::Zero(), v128::Sub(vLeveldB, vThreshold));

	// Run envelopes four times
	v128 aEnvelopeOutput[4];
	const v128 aEnvelopeInput[4] = {
		v128::Splat<0>(vOverThresholddB),
		v128::Splat<1>(vOverThresholddB),
		v128::Splat<2>(vOverThresholddB),
		v128::Splat<3>(vOverThresholddB)
	};

	for (int i = 0; i < 4; i++)
	{
		v128 vAttackState = rEnvelopeState;
		v128 vReleaseState = rEnvelopeState;
		const v128 vMask = v128::CompareGE(aEnvelopeInput[i], rEnvelopeState);

		m_AttackEnvelope.Run(aEnvelopeInput[i], vAttackState);
		m_ReleaseEnvelope.Run(aEnvelopeInput[i], vReleaseState);

		aEnvelopeOutput[i] = rEnvelopeState = v128::Select(vReleaseState, vAttackState, vMask);
	}

	// Pack envelope outputs: [env0, env1, env2, env3]
	const v128 vXZXZ = v128::MergeLow(aEnvelopeOutput[0], aEnvelopeOutput[2]);
	const v128 vYWYW = v128::MergeLow(aEnvelopeOutput[1], aEnvelopeOutput[3]);
	const v128 vEnvelope = v128::MergeLow(vXZXZ, vYWYW);

	// Transfer function
	const v128 vGainReductiondB = v128::Mul(vEnvelope, vRatioMinusOne);
	const v128 vGainReduction = FAudioUtil::ConvertdB2Linear(vGainReductiondB);

	return v128::Mul(vGainReduction, vMakeupGain);
}
