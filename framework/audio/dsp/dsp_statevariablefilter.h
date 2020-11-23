// ----------------------------------------------------------------
// File: dsp_statevariablefilter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/dsp.h>

// ----------------------------------------------------------------
// Class:		FMixerDSP_StateFilter
// Description: N/A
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

	FMixerDSP_StateVariableFilter(LFilter Filter, fp32 Frequency, fp32 Q = 1.4142f);

	void Reset();
	void SetFilter(LFilter);
	void SetFrequency(fp32);
	void SetQ(fp32);

	// Reset
	virtual void Reset(const FAudioMixerContext&) override;
	// Process buffer
	virtual void Process(const FAudioMixerContext&) override;

private:
	void Recalculate(const FAudioMixerContext&);

	struct LState
	{
		fp32 m_Low;
		fp32 m_High;
		fp32 m_Band;
		fp32 m_Notch;
	} m_States[F_AUDIO_MAX_CHANNELS];

	fp32 m_Frequency = 0.0f;
	fp32 m_kF = 0.0f;
	fp32 m_kQ = 0.0f;
	int8 m_iSelectedOutput = 0;
};
