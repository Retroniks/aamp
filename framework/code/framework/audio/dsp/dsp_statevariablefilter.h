// ----------------------------------------------------------------
// File: dsp_statevariablefilter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_StateFilter
// Description:	N/A
// ----------------------------------------------------------------
class FMixerDSP_StateVariableFilter : public FMixerDSP
{
	struct LState
	{
		float32 m_Low;
		float32 m_High;
		float32 m_Band;
		float32 m_Notch;
	} m_States[F_AUDIO_MAX_CHANNELS];

public:
	enum class LFilter
	{
		LOWPASS,
		HIGHPASS,
		BANDPASS,
		NOTCH
	};

	struct LParameters
	{
		// Filter type (lowpass, highpass, bandpass, notch)
		LFilter m_Filter = LFilter::LOWPASS;
		// Cutoff frequency in Hz
		float32 m_Frequency = 1000.0f;
		// Resonance (Q factor, typically 0.5 to 10.0)
		float32 m_Q = 1.4142f;
	};

	FMixerDSP_StateVariableFilter(const LParameters& Parameters);
	~FMixerDSP_StateVariableFilter() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Apply parameters (thread-safe)
	void ApplyParameters(const LParameters& Parameters);
	// Returns current parameters (thread-safe)
	LParameters GetParameters() const;

private:
	void Reset();
	void Recalculate(const FAudioMixInfo&);

private:
	std::atomic<LFilter> m_Filter;
	std::atomic<float32> m_Frequency;
	std::atomic<float32> m_Q;
	float32 m_CalculatedFrequency = 0.0f;
	float32 m_kF = 0.0f;
};
