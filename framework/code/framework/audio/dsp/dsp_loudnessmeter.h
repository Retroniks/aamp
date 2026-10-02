// ----------------------------------------------------------------
// File: dsp_loudnessmeter.h
//
// Implements an ITU-R BS.1770-4 / EBU R128 loudness meter.
//
// Produces three loudness values (in LUFS):
//   Momentary  (M) - 400 ms sliding window, no gating
//   Short-term (S) - 3 s sliding window, no gating
//   Integrated (I) - gated measurement since last ResetIntegrated()
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_LoudnessMeter
// Description:	ITU-R BS.1770-4 / EBU R128 loudness meter
// ----------------------------------------------------------------
class FMixerDSP_LoudnessMeter : public FMixerDSP
{
public:
	// Typical game audio mastering target
	static inline constexpr float32 TARGET_LUFS = -18.0f;

	FMixerDSP_LoudnessMeter();
	~FMixerDSP_LoudnessMeter() = default;

	// Reset all state and recalculate K-weighting filter coefficients
	virtual void Reset(const FAudioMixInfo&) override final;
	// Analyse the current buffer; does not modify samples
	virtual void Process(const FAudioMixInfo&) override final;

	// Clears integrated measurement history and resets the ring buffer
	void ResetIntegrated();

	// Returns momentary loudness (LUFS, 400 ms window). Thread-safe.
	float32 GetMomentary() const { return m_MomentaryLUFS.load(std::memory_order_relaxed); }
	// Returns short-term loudness (LUFS, 3 s window). Thread-safe.
	float32 GetShortTerm() const { return m_ShortTermLUFS.load(std::memory_order_relaxed); }
	// Returns integrated loudness (LUFS, gated, since last reset). Thread-safe.
	float32 GetIntegrated() const { return m_IntegratedLUFS.load(std::memory_order_relaxed); }
	// Returns the max momentary loudness since the last reset in LUFS, thread safe
	float32 GetMaxMomentary() const { return m_MaxMomentaryLUFS.load(std::memory_order_relaxed); }
	// Returns the max short-term loudness since the last reset in LUFS, thread safe
	float32 GetMaxShortTerm() const { return m_MaxShortTermLUFS.load(std::memory_order_relaxed); }

private:
	// Biquad filter state (direct-form II): x = input history, y = output history
	struct LBiquadState
	{
		float32 x[2] = {};
		float32 y[2] = {};
	};

	// Biquad filter coefficients: b = numerator, a = denominator
	struct LBiquadCoeffs
	{
		float32 b[3] = {};
		float32 a[2] = {};
	};

	// Compute K-weighting biquad coefficients for the given sample rate
	void CalculateKWeightingCoeffs(uint32 SampleRate);
	// Run a single sample through a direct-form II biquad
	float32 RunBiquad(LBiquadState& rState, const LBiquadCoeffs& Coeffs, float32 X);
	// Called once per completed 100 ms block
	void OnBlockComplete(uint32 nChannels);
	// Add the power of a 400 ms gating block to the integrated histogram
	void AddGatingBlock(float32 Power);
	// Average power of the last nBlocks of the ring buffer, blocks before the start count as silence
	float32 AverageRingPower(int nBlocks) const;
	// Two-pass gated integrated loudness over the integrated histogram
	float32 ComputeIntegratedLUFS() const;
	// Convert weighted mean-square power to LUFS
	static float32 PowerToLUFS(float32 Power);

private:
	// Ring buffer size (must be >= 30 for 3 s short-term window)
	static constexpr int RING_SIZE = 32;
	// Integrated histogram bins of 0.1 LU from the -70 LUFS absolute gate up to HISTOGRAM_MAX_LUFS
	static constexpr int HISTOGRAM_BINS = 800;
	// Upper end of the integrated histogram, louder gating blocks go in the last bin
	static constexpr float32 HISTOGRAM_MAX_LUFS = 10.0f;
	// K-weighting stage 1 state per channel (high-shelf pre-filter, ~1682 Hz +4 dB)
	LBiquadState m_aStage1[F_AUDIO_MAX_CHANNELS];
	// K-weighting stage 2 state per channel (Butterworth high-pass, ~38 Hz)
	LBiquadState m_aStage2[F_AUDIO_MAX_CHANNELS];
	// K-weighting stage 1 coefficients
	LBiquadCoeffs m_Stage1Coeffs;
	// K-weighting stage 2 coefficients
	LBiquadCoeffs m_Stage2Coeffs;
	// Per-channel mean-square energy accumulator for the current 100 ms block
	float32 m_aBlockEnergy[F_AUDIO_MAX_CHANNELS] = {};
	// Number of samples accumulated in the current block
	int m_nBlockSamplesAccumulated = 0;
	// Block size in samples (SampleRate / 10)
	int m_nBlockSizeInSamples = 0;
	// Write index for the ring buffer
	int m_iRingHead = 0;
	// Number of valid entries in the ring buffer
	int m_nRingCount = 0;
	// Circular ring buffer of weighted block powers (last RING_SIZE blocks)
	float32 m_aRingBuffer[RING_SIZE] = {};
	// Number of gating blocks in each integrated histogram bin
	uint32 m_aHistogramCount[HISTOGRAM_BINS] = {};
	// Summed power of the gating blocks in each integrated histogram bin, which keeps the mean exact within a bin
	float64 m_aHistogramPower[HISTOGRAM_BINS] = {};
	// Last calculated momentary loudness (audio thread writes, UI thread reads)
	std::atomic<float32> m_MomentaryLUFS;
	// Last calculated short-term loudness (audio thread writes, UI thread reads)
	std::atomic<float32> m_ShortTermLUFS;
	// Last calculated integrated loudness (audio thread writes, UI thread reads)
	std::atomic<float32> m_IntegratedLUFS;
	// Max momentary loudness since the last reset (audio thread writes, UI thread reads)
	std::atomic<float32> m_MaxMomentaryLUFS;
	// Max short-term loudness since the last reset (audio thread writes, UI thread reads)
	std::atomic<float32> m_MaxShortTermLUFS;
};
