// ----------------------------------------------------------------
// File: dsp_spectrumanalyzer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/circularbuffer.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_SpectrumAnalyzer
// Description:	FFT-based spectrum analyzer
// ----------------------------------------------------------------
class FMixerDSP_SpectrumAnalyzer : public FMixerDSP
{
public:
	struct LParameters
	{
		// Number of frequency bars
		int m_nBars = 32;
		// FFT window size (must be a power of 2, minimum 512)
		int m_FFTSize = 2048;
		// Bar attack time (seconds)
		float32 m_AttackTime = 0.005f;
		// Bar release time (seconds)
		float32 m_ReleaseTime = 0.25f;
		// Frequency of the lowest bar (Hz)
		float32 m_MinFrequency = 20.0f;
		// Frequency of the highest bar (Hz)
		float32 m_MaxFrequency = 20000.0f;
	};

	// Presets
	static const LParameters PRESET_DEFAULT;	// 32 bars, full audible range
	static const LParameters PRESET_DETAILED;	// 64 bars, full range, higher FFT resolution
	static const LParameters PRESET_NOTES;		// 88 bars, A1 - C8, one per note (A0 octave skipped for resolution)

public:
	FMixerDSP_SpectrumAnalyzer(const LParameters& Params);
	~FMixerDSP_SpectrumAnalyzer() = default;

	// Reallocate and recalculate all internal state, not thread-safe with Compute()
	virtual void Reset(const FAudioMixInfo&) override final;
	// Downmix the buffer to mono and accumulate the samples (audio thread only)
	virtual void Process(const FAudioMixInfo&) override final;

	// Clear bars and discard captured samples
	void Restart();
	// Compute FFT and update bar magnitudes
	void Compute();

	// Returns bar magnitude by index (normalized linear, 0-1 for unclipped audio)
	float32 GetBar(int iBar) const { return m_Bars[iBar]; }
	// Returns number of bars
	int GetNumBars() const { return m_Parameters.m_nBars; }
	// Returns creation parameters
	const LParameters& GetParameters() const { return m_Parameters; }

private:
	// Run in-place radix-2 DIT FFT on complex interleaved data (re0, im0, re1, im1, ...)
	void RunFFT(float32* pData) const;

private:
	// Maximum supported audio callback size in frames
	static constexpr int MAX_CALLBACK_FRAMES = 4096;

	// Creation parameters
	LParameters m_Parameters;
	// Hann window coefficients (size: FFT_SIZE)
	FArray<float32> m_Window;
	// FFT working buffer, complex interleaved (size: 2 * FFT_SIZE)
	FArray<float32> m_FFTBuffer;
	// Twiddle factor table, cos/sin pairs (size: FFT_SIZE)
	FArray<float32> m_Twiddle;
	// Bit-reversal permutation table (size: FFT_SIZE)
	FArray<int> m_BitReversal;
	// Bar magnitudes after smoothing (size: nBars)
	FArray<float32> m_Bars;
	// Per-bar envelope state (size: nBars)
	FArray<float32> m_BarState;
	// First FFT bin for each bar, inclusive (size: nBars)
	FArray<int> m_BarBinStart;
	// Last FFT bin for each bar, inclusive (size: nBars)
	FArray<int> m_BarBinEnd;
	// Downmix scratch buffer used by Process() on the audio thread (size: MAX_CALLBACK_FRAMES)
	FArray<float32> m_DownmixScratch;
	// Sample capture ring buffer (mono, written by audio thread)
	FSPSCCircularBufferHeap<float32> m_SampleBuffer;
	// Per-sample exponential decay coefficient for bar attack smoothing
	float32 m_AttackDecay = 0.0f;
	// Per-sample exponential decay coefficient for bar release smoothing
	float32 m_ReleaseDecay = 0.0f;
	// Write count snapshot from the last Compute() call, used to measure elapsed audio samples
	uint m_LastComputeWriteCount = 0;
	// Write count snapshot from the last Restart() call, older samples are not used
	uint m_RestartWriteCount = 0;
	// Cached sample rate (set in Reset)
	uint32 m_SampleRate = 0;
};
