// ----------------------------------------------------------------
// File: dsp_fdn_reverb.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>
#include <framework/base/cpu/v128.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_FDNReverb
// Description:	Feedback Delay Network reverb with 4 delay lines
//				mixed through a Hadamard matrix. The Hadamard
//				multiply is implemented entirely with v128 adds and
//				subtracts (no actual matrix multiply needed). Each
//				delay line has a one-pole lowpass damping filter.
//				Includes configurable pre-delay, early reflections
//				via a tapped delay line, and stereo output.
// ----------------------------------------------------------------
class alignas(16) FMixerDSP_FDNReverb : public FMixerDSP
{
public:
	struct LParameters
	{
		float32 m_DecayTime;	// Seconds [0.1, 30.0]
		float32 m_RoomSize;		// [0, 1]
		float32 m_Damping;		// [0, 1]
		float32 m_PreDelayMs;	// Milliseconds [0, 100]
		float32 m_EarlyLevel;	// [0, 1]
		float32 m_LateLevel;	// [0, 1]
		float32 m_Dry;			// [0, 1]
		float32 m_Width;		// [0, 1]
	};

	// Presets
	static const LParameters ms_PresetSmallRoom;
	static const LParameters ms_PresetMediumRoom;
	static const LParameters ms_PresetLargeHall;
	static const LParameters ms_PresetCathedral;
	static const LParameters ms_PresetPlate;

	FMixerDSP_FDNReverb();
	~FMixerDSP_FDNReverb();

	// Apply parameters
	void ApplyParameters(const LParameters& Parameters);
	// Returns current parameters
	const LParameters& GetParameters() const { return m_Parameters; }

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

private:
	void AllocateBuffers();
	void FreeBuffers();
	void ClearBuffers();
	void RecalculateCoefficients();

private:
	// Base delay lengths in samples at 48000 Hz (prime numbers for maximal density)
	static constexpr int ms_nDelayLines = 4;
	static constexpr int ms_aBaseDelays[ms_nDelayLines] = {
		1697, 1759, 1621, 1549
	};

	// Early reflection tap offsets in samples at 48000 Hz
	static constexpr int ms_nEarlyTaps = 7;
	static constexpr int ms_aEarlyTapDelays[ms_nEarlyTaps] = {
		155, 304, 413, 579, 759, 961, 1122
	};
	static constexpr float32 ms_aEarlyTapGains[ms_nEarlyTaps] = {
		0.85f, 0.72f, 0.60f, 0.50f, 0.42f, 0.35f, 0.30f
	};

	// FDN delay line state
	struct LDelayLine
	{
		// Circular buffer
		float32* m_pBuffer;
		// Buffer length in samples
		int m_Length;
		// Write position (oldest sample location)
		int m_iWrite;
	};

	// Damping filter state (one per delay line, stored as v128)
	v128 m_DampState;
	// Lowpass damping coefficient
	v128 m_DampCoeff;
	// Inverse lowpass damping coefficient (1 - DampCoeff)
	v128 m_DampCoeffInv;
	// Per-line feedback gain (computed from decay time and delay length)
	v128 m_Feedback;
	// Input distribution across 4 delay lines
	v128 m_InputGains;

	// 4 delay lines for the FDN
	LDelayLine m_aDelayLines[ms_nDelayLines];

	// Pre-delay circular buffer
	float32* m_pPreDelayBuffer;
	// Pre-delay buffer length in samples
	int m_nPreDelayLength;
	// Pre-delay write position
	int m_iPreDelayWrite;
	// Active pre-delay duration in samples
	int m_nPreDelaySamples;

	// Early reflections circular buffer
	float32* m_pEarlyBuffer;
	// Early reflections buffer length in samples
	int m_nEarlyLength;
	// Early reflections write position
	int m_iEarlyWrite;
	// Scaled tap offsets for current sample rate
	int m_aEarlyTapOffsets[ms_nEarlyTaps];

	// Derived wet gain (main)
	float32 m_Wet1;
	// Derived wet gain (stereo crossfeed)
	float32 m_Wet2;

	// Current sample rate
	uint32 m_SampleRate;

	// Parameters
	LParameters m_Parameters;
};
