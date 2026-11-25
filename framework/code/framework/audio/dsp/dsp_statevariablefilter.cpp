// ----------------------------------------------------------------
// File: dsp_statevariablefilter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/mixer/mixer.h>
#include "dsp_statevariablefilter.h"

#define STATE_FILTER_OVERSAMPLING 2

// ----------------------------------------------------------------
// Function:	FMixerDSP_StateVariableFilter
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_StateVariableFilter::FMixerDSP_StateVariableFilter(const LParameters& Parameters)
{
	Reset();
	ApplyParameters(Parameters);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Reset(const FAudioMixInfo& Context)
{
	Reset();
	Recalculate(Context);
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Process(const FAudioMixInfo& Context)
{
	if (m_Frequency.load(std::memory_order_relaxed) != m_CalculatedFrequency)
		Recalculate(Context);

	const auto kF = m_kF;
	const auto kQ = m_Q.load(std::memory_order_relaxed);
	const auto iSelectedOutput = uint(m_Filter.load(std::memory_order_relaxed));

	for (uint i = 0, c = 0; i < Context.m_nSamples; i++, c++)
	{
		if (c == Context.m_nChannels)
			c = 0;

		LState& rState = m_States[c];
		float32& rSample = Context.m_pBuffer[i];

		for (int j = 0; j < STATE_FILTER_OVERSAMPLING; j++)
		{
			rState.m_Low += kF * rState.m_Band;
			rState.m_High = rSample - rState.m_Band - rState.m_Low - kQ * rState.m_Band;
			rState.m_Band += kF * rState.m_High;
			rState.m_Notch = rState.m_High + rState.m_Low;
		}

		rSample = ((float32*)&rState)[iSelectedOutput];
	}
}

// ----------------------------------------------------------------
// Function:	ApplyParameters
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::ApplyParameters(const LParameters& Parameters)
{
	m_Filter.store(Parameters.m_Filter, std::memory_order_relaxed);
	m_Frequency.store(Parameters.m_Frequency, std::memory_order_relaxed);
	m_Q.store(Parameters.m_Q, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	GetParameters
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_StateVariableFilter::LParameters FMixerDSP_StateVariableFilter::GetParameters() const
{
	LParameters Parameters;
	Parameters.m_Filter = m_Filter.load(std::memory_order_relaxed);
	Parameters.m_Frequency = m_Frequency.load(std::memory_order_relaxed);
	Parameters.m_Q = m_Q.load(std::memory_order_relaxed);

	return Parameters;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Reset()
{
	FMemory::Zero(m_States);
}

// ----------------------------------------------------------------
// Function:	Recalculate
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_StateVariableFilter::Recalculate(const FAudioMixInfo& Context)
{
	F_ASSERT(Context.m_SampleRate > 0);
	m_CalculatedFrequency = m_Frequency.load(std::memory_order_relaxed);
	m_kF = 2.0f * FMath::Sin(FMath::Numbers<float32>::PI * m_CalculatedFrequency / (Context.m_SampleRate * STATE_FILTER_OVERSAMPLING));
}
