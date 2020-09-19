// ----------------------------------------------------------------
// File: dsp_statevariablefilter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/mixer/mixer.h>
#include "dsp_statevariablefilter.h"

#define STATE_FILTER_OVERSAMPLING 2

// ----------------------------------------------------------------
// Class:		FMixerDSP_StateFilter
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_StateVariableFilter::FMixerDSP_StateVariableFilter(LFilter Filter, fp32 Frequency, fp32 Q)
{
	Reset();
	SetQ(Q);
	SetFilter(Filter);
	SetFrequency(Frequency);
}

// ----------------------------------------------------------------
// Class:		Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Reset()
{
	FMemory::Zero(m_States);
}

// ----------------------------------------------------------------
// Class:		SetFilter
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::SetFilter(LFilter Filter)
{
	m_iSelectedOutput = int(Filter);
}

// ----------------------------------------------------------------
// Class:		SetFrequency
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::SetFrequency(fp32 Frequency)
{
	m_Frequency = Frequency;
	m_kF = -1.0f;
}

// ----------------------------------------------------------------
// Class:		SetResonance
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::SetQ(fp32 Q)
{
	m_kQ = Q;
}

// ----------------------------------------------------------------
// Class:		Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Reset(const FMixerContext& Context)
{
	Reset();
	Recalculate(Context);
}

// ----------------------------------------------------------------
// Class:		Process
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Process(const FMixerContext& Context)
{
	if (m_kF < 0)
		Recalculate(Context);

	const auto kF = m_kF;
	const auto kQ = m_kQ;
	const auto iSelectedOutput = m_iSelectedOutput;

	for (int i = 0, c = 0; i < Context.m_nSamples; i++, c++)
	{
		if (c == Context.m_nChannels)
			c = 0;

		LState& rState = m_States[c];
		fp32& rSample = Context.m_pBuffer[i];

		for (int j = 0; j < STATE_FILTER_OVERSAMPLING; j++)
		{
			rState.m_Low += kF * rState.m_Band;
			rState.m_High = rSample - rState.m_Band - rState.m_Low - kQ * rState.m_Band;
			rState.m_Band += kF * rState.m_High;
			rState.m_Notch = rState.m_High + rState.m_Low;
		}

		rSample = ((fp32*)&rState)[iSelectedOutput];
	 }
}

// ----------------------------------------------------------------
// Class:		Recalculate
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Recalculate(const FMixerContext& Context)
{
	F_ASSERT(Context.m_SampleRate > 0);
	m_kF = 2.0f * FMath::Sin(FMath::PI * m_Frequency / (Context.m_SampleRate * STATE_FILTER_OVERSAMPLING));
}
