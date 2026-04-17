// ----------------------------------------------------------------
// File: dsp_chorus.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/math.h>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_Chorus
// Description:	N/A
// ----------------------------------------------------------------
class FMixerDSP_Chorus : public FMixerDSP
{
public:
	struct LParameters
	{
		// Base delay time in milliseconds (must be > 0, and > DepthMs)
		float32 m_DelayMs;
		// Modulation depth in milliseconds (must be > 0, and < DelayMs)
		float32 m_DepthMs;
		// LFO rate in Hz (must be > 0)
		float32 m_RateHz;
		// Feedback amount [0, 1)
		float32 m_Feedback;
		// Wet mix [0, 1]
		float32 m_Wet;
		// Dry mix [0, 1]
		float32 m_Dry;
	};

	FMixerDSP_Chorus();
	~FMixerDSP_Chorus();

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Apply parameters
	void ApplyParameters(const LParameters& Parameters);
	// Returns current parameters
	const LParameters& GetParameters() const { return m_Parameters; }

private:
	void AllocateBuffers();
	void FreeBuffers();
	void RecalculateLFO();

private:
	static constexpr int ms_SinTableSize = 1024;
	F_ASSERT_STATIC(FMath::IsPowerOfTwo(ms_SinTableSize));

	// LFO sine table (normalized -1 to +1)
	float32 m_aSinTable[ms_SinTableSize];

	// LFO state
	float32 m_aLFOPhase[2];			// Phase for left/right channels [0, 1]
	float32 m_LFOPhaseIncrement;	// Phase increment per sample

	// Delay buffers (stereo)
	float32* m_pDelayBuffers[2];
	int m_DelayBufferSize;
	int m_WriteIndex;

	// Derived parameters (in samples)
	float32 m_DelaySamples;
	float32 m_DepthSamples;

	// Current sample rate
	uint32 m_SampleRate;

	// Parameters
	LParameters m_Parameters;
};
