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
public:
	enum class LFilter
	{
		LOWPASS,
		HIGHPASS,
		BANDPASS,
		NOTCH
	};

	FMixerDSP_StateVariableFilter(LFilter Filter, float32 Frequency, float32 Q = 1.4142f);
	~FMixerDSP_StateVariableFilter() = default;

	// Reset
	virtual void Reset(const FAudioMixInfo&) override final;
	// Process buffer
	virtual void Process(const FAudioMixInfo&) override final;

	// Reset filter state for all channels
	void Reset();
	// Set filter type (lowpass, highpass, bandpass, notch)
	void SetFilter(LFilter);
	// Set cutoff frequency in Hz
	void SetFrequency(float32);
	// Set resonance (Q factor, typically 0.5 to 10.0)
	void SetQ(float32);

private:
	void Recalculate(const FAudioMixInfo&);

	struct LState
	{
		float32 m_Low;
		float32 m_High;
		float32 m_Band;
		float32 m_Notch;
	} m_States[F_AUDIO_MAX_CHANNELS];

	LFilter m_Filter = LFilter::LOWPASS;
	float32 m_Frequency = 0.0f;
	float32 m_kF = 0.0f;
	float32 m_kQ = 0.0f;
};
