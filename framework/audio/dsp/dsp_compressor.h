// ----------------------------------------------------------------
// File: dsp_compressor.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/dsp.h>
#include "envelope.h"

// ----------------------------------------------------------------
// Class:		FMixerDSP_Compressor
// Description:	Dynamic range compressor with sidechain support
// ----------------------------------------------------------------
class FMixerDSP_Compressor : public FMixerDSP
{
public:
	struct LParameters
	{
		// Compression ratio (0 = inf)
		float32 m_Ratio = 1.0f / 4.0f;
		// Threshold (dB)
		float32 m_Threshold = -5.0f;
		// Attack time (seconds)
		float32 m_AttackTime = 0.1f;
		// Release time (seconds)
		float32 m_ReleaseTime = 2.0f;
		// Post gain control (linear)
		float32 m_MakeupGain = 1.0f;
		// RMS window (seconds)
		float32 m_RMSWindow = 5.0f / 1000.0f;
		// If true use RMS, otherwise use peak
		bool m_bUseRMS = false;
	};

	FMixerDSP_Compressor(const LParameters& Params, bool bApply = true);
	~FMixerDSP_Compressor() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Returns creation parameters
	const LParameters& GetParameters() const { return m_Parameters; }
	// Returns the last level (used for debug purposes only)
	float32 GetLevel() const { return m_LastLevel.load(std::memory_order_relaxed); }
	// Returns the last calculated gain reduction
	float32 GetGainReduction() const { return m_LastGainReduction.load(std::memory_order_relaxed); }
	// Returns whether the compressor applies the gain reduction
	bool GetApply() const { return m_bApply; }

private:
	void ProcessRMSAny(float32* pBuffer, int nSamples, int nChannels);
	void ProcessPeakAny(float32* pBuffer, int nSamples, int nChannels);
	void ProcessCalcRMSAny(const float32* pBuffer, int nSamples, int nChannels);
	void ProcessCalcPeakAny(const float32* pBuffer, int nSamples, int nChannels);

	// 2.0 SIMD specialization
	void ProcessRMS2(float32* pBuffer, int nSamples);
	void ProcessPeak2(float32* pBuffer, int nSamples);
	void ProcessCalcRMS2(const float32* pBuffer, int nSamples);
	void ProcessCalcPeak2(const float32* pBuffer, int nSamples);

	// 5.1 SIMD specialization
	void ProcessRMS6(float32* pBuffer, int nSamples);
	void ProcessPeak6(float32* pBuffer, int nSamples);
	void ProcessCalcRMS6(const float32* pBuffer, int nSamples);
	void ProcessCalcPeak6(const float32* pBuffer, int nSamples);

	// 7.1 SIMD specialization
	void ProcessRMS8(float32* pBuffer, int nSamples);
	void ProcessPeak8(float32* pBuffer, int nSamples);
	void ProcessCalcRMS8(const float32* pBuffer, int nSamples);
	void ProcessCalcPeak8(const float32* pBuffer, int nSamples);

	// Run envelopes and return a linear gain reduction (scalar)
	float32 RunEnvelopes(float32 Level);
	// Run envelopes 4 times and return 4 gain reductions (SIMD)
	v128 RunEnvelopes4(v128 Levels, v128& rEnvelopeState);

private:
	// Small DC offset to avoid log(0) in level detection
	static inline constexpr float32 DC_OFFSET = 1e-15f;
	static inline const v128 DC_OFFSET_V128 = v128::Scalar(DC_OFFSET);

	// Creation parameters
	LParameters m_Parameters;
	// Attack envelope follower
	FEnvelope m_AttackEnvelope;
	// Release envelope follower
	FEnvelope m_ReleaseEnvelope;
	// RMS mean square envelope follower
	FEnvelope m_MeanSquareEnvelope;
	// Mean square level
	float32 m_MeanSquare;
	// Over-threshold envelope state (dB)
	float32 m_EnvelopeState;
	// Compression ratio minus one
	float32 m_RatioMinusOne;
	// Last calculated level (mostly for debug)
	std::atomic<float32> m_LastLevel;
	// Last calculated gain reduction (mostly for debug)
	std::atomic<float32> m_LastGainReduction;
	// Apply gain reduction to buffer
	bool m_bApply;
};

// ----------------------------------------------------------------
// Class:		FMixerDSP_CompressorApply
// Description:	Applies gain reduction from another compressor
// 				for sidechain compression
// ----------------------------------------------------------------
class FMixerDSP_CompressorApply : public FMixerDSP
{
public:
	FMixerDSP_CompressorApply(const FMixerDSP_Compressor* pCompressor) : m_pCompressor(pCompressor) { }
	~FMixerDSP_CompressorApply() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	// Source compressor to read gain reduction from
	const FMixerDSP_Compressor* m_pCompressor;
};

// ----------------------------------------------------------------
// Function:	RunEnvelopes
// Description:	Scalar envelope follower. Assumes FTZ is enabled.
// ----------------------------------------------------------------
F_INLINE float32 FMixerDSP_Compressor::RunEnvelopes(float32 Level)
{
	const float32 LeveldB = FAudioUtil::ConvertLinear2dB(Level + DC_OFFSET);
	const float32 OverThresholddB = FMax(0.0f, LeveldB - m_Parameters.m_Threshold);

	// Run envelopes
	float32 AttackState = m_EnvelopeState;
	float32 ReleaseState = m_EnvelopeState;

	m_AttackEnvelope.Run(OverThresholddB, AttackState); // Attack
	m_ReleaseEnvelope.Run(OverThresholddB, ReleaseState); // Release

	m_EnvelopeState = OverThresholddB >= m_EnvelopeState ? AttackState : ReleaseState;

	// Transfer function
	const float32 GainReductiondB = m_EnvelopeState * m_RatioMinusOne;
	const float32 GainReduction = FAudioUtil::ConvertdB2Linear(GainReductiondB);

	return GainReduction * m_Parameters.m_MakeupGain;
}

// ----------------------------------------------------------------
// Function:	RunEnvelopes4
// Description:	Run 4 sequential frames through the envelope follower.
//				Assumes FTZ is enabled.
// ----------------------------------------------------------------
F_INLINE v128 FMixerDSP_Compressor::RunEnvelopes4(v128 Levels, v128& rEnvelopeState)
{
	const v128 Threshold = v128::Scalar(m_Parameters.m_Threshold);
	const v128 MakeupGain = v128::Scalar(m_Parameters.m_MakeupGain);
	const v128 RatioMinusOne = v128::Scalar(m_RatioMinusOne);

	const v128 LeveldB = FAudioUtil::ConvertLinear2dB(v128::Add(Levels, DC_OFFSET_V128));
	const v128 OverThresholddB = v128::Max(v128::Zero(), v128::Sub(LeveldB, Threshold));

	// Run envelopes four times
	v128 aEnvelopeOutput[4];
	const v128 aEnvelopeInput[4] = {
		v128::Splat<0>(OverThresholddB),
		v128::Splat<1>(OverThresholddB),
		v128::Splat<2>(OverThresholddB),
		v128::Splat<3>(OverThresholddB)
	};

	for (int i = 0; i < 4; i++)
	{
		const v128 Mask = v128::CompareGE(aEnvelopeInput[i], rEnvelopeState);

		v128 AttackState = rEnvelopeState;
		v128 ReleaseState = rEnvelopeState;

		m_AttackEnvelope.Run(aEnvelopeInput[i], AttackState);
		m_ReleaseEnvelope.Run(aEnvelopeInput[i], ReleaseState);

		aEnvelopeOutput[i] = rEnvelopeState = v128::Select(ReleaseState, AttackState, Mask);
	}

	const v128 EnvelopeOutput_xzxz = v128::InterleaveLow(aEnvelopeOutput[0], aEnvelopeOutput[2]);
	const v128 EnvelopeOutput_ywyw = v128::InterleaveLow(aEnvelopeOutput[1], aEnvelopeOutput[3]);
	const v128 EnvelopeOutput_xyzw = v128::InterleaveLow(EnvelopeOutput_xzxz, EnvelopeOutput_ywyw);

	// Transfer function
	const v128 GainReductiondB = v128::Mul(EnvelopeOutput_xyzw, RatioMinusOne);
	const v128 GainReduction = FAudioUtil::ConvertdB2Linear(GainReductiondB);

	return v128::Mul(GainReduction, MakeupGain);
}
