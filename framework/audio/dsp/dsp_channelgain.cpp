// ----------------------------------------------------------------
// File: dsp_channelgain.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_channelgain.h"

// ----------------------------------------------------------------
// Function:	FMixerDSP_ChannelGain
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_ChannelGain::FMixerDSP_ChannelGain()
{
	// Initialize all channels to unity gain
	for (int i = 0; i < F_AUDIO_MAX_CHANNELS; i++)
		m_aGains[i] = 1.0f;
}

// ----------------------------------------------------------------
// Function:	SetChannelGain
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelGain::SetChannelGain(int iChannel, float32 Gain)
{
	F_ASSERT(iChannel >= 0 && iChannel < F_AUDIO_MAX_CHANNELS);
	m_aGains[iChannel] = Gain;
}

// ----------------------------------------------------------------
// Function:	GetChannelGain
// Description: N/A
// ----------------------------------------------------------------
float32 FMixerDSP_ChannelGain::GetChannelGain(int iChannel) const
{
	F_ASSERT(iChannel >= 0 && iChannel < F_AUDIO_MAX_CHANNELS);
	return m_aGains[iChannel];
}

// ----------------------------------------------------------------
// Function:	SetAllChannels
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelGain::SetAllChannels(float32 Gain)
{
	for (int i = 0; i < F_AUDIO_MAX_CHANNELS; i++)
		m_aGains[i] = Gain;
}

// ----------------------------------------------------------------
// Function:	MuteChannel
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelGain::MuteChannel(int iChannel)
{
	SetChannelGain(iChannel, 0.0f);
}

// ----------------------------------------------------------------
// Function:	UnmuteChannel
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelGain::UnmuteChannel(int iChannel)
{
	SetChannelGain(iChannel, 1.0f);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_ChannelGain::Reset(const FAudioMixInfo&)
{
	// No state to reset (gains are persistent parameters)
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Applies per-channel gain to the interleaved buffer.
// ----------------------------------------------------------------
void FMixerDSP_ChannelGain::Process(const FAudioMixInfo& Context)
{
	float32* pBuffer = Context.m_pBuffer;
	const int nSamples = Context.m_nSamples;
	const int nChannels = Context.m_nChannels;

	// Fast path for stereo using v128
	if (nChannels == 2)
	{
		const v128 Gains = v128::Load(m_aGains[0], m_aGains[1], m_aGains[0], m_aGains[1]);
		const int nSamples4 = nSamples & ~3;

		// Process 4 samples (2 stereo frames) at a time
		for (int i = 0; i < nSamples4; i += 4)
		{
			const v128 Samples = v128::Load(&pBuffer[i]);
			const v128 Result = v128::Mul(Samples, Gains);
			v128::Store(Result, &pBuffer[i]);
		}

		// Handle remaining samples
		for (int i = nSamples4; i < nSamples; i++)
			pBuffer[i] *= m_aGains[i & 1];

		return;
	}

	// Fast path for quad (4ch) using v128
	if (nChannels == 4)
	{
		const v128 Gains = v128::Load(m_aGains[0], m_aGains[1], m_aGains[2], m_aGains[3]);
		const int nSamples4 = nSamples & ~3;

		// Process 4 samples (1 quad frame) at a time
		for (int i = 0; i < nSamples4; i += 4)
		{
			const v128 Samples = v128::Load(&pBuffer[i]);
			const v128 Result = v128::Mul(Samples, Gains);
			v128::Store(Result, &pBuffer[i]);
		}

		// Handle remaining samples
		for (int i = nSamples4; i < nSamples; i++)
			pBuffer[i] *= m_aGains[i & 3];

		return;
	}

	// Fast path for 5.1 (6ch) using v128
	if (nChannels == 6)
	{
		const v128 Gains0 = v128::Load(m_aGains[0], m_aGains[1], m_aGains[2], m_aGains[3]);
		const v128 Gains1 = v128::Load(m_aGains[4], m_aGains[5], m_aGains[0], m_aGains[1]);
		const v128 Gains2 = v128::Load(m_aGains[2], m_aGains[3], m_aGains[4], m_aGains[5]);

		// Process 12 samples (2 frames) at a time
		const int nSamples12 = nSamples & ~11;
		for (int i = 0; i < nSamples12; i += 12)
		{
			v128::Store(v128::Mul(v128::Load(&pBuffer[i + 0]), Gains0), &pBuffer[i + 0]);
			v128::Store(v128::Mul(v128::Load(&pBuffer[i + 4]), Gains1), &pBuffer[i + 4]);
			v128::Store(v128::Mul(v128::Load(&pBuffer[i + 8]), Gains2), &pBuffer[i + 8]);
		}

		// Handle remaining samples (scalar fallback)
		for (int i = nSamples12; i < nSamples; i++)
			pBuffer[i] *= m_aGains[i % 6];

		return;
	}

	// Fast path for 7.1 (8ch) using v128
	if (nChannels == 8)
	{
		const v128 Gains0 = v128::Load(m_aGains[0], m_aGains[1], m_aGains[2], m_aGains[3]);
		const v128 Gains1 = v128::Load(m_aGains[4], m_aGains[5], m_aGains[6], m_aGains[7]);
		const int nSamples8 = nSamples & ~7;

		// Process 8 samples (1 frame) at a time
		for (int i = 0; i < nSamples8; i += 8)
		{
			v128::Store(v128::Mul(v128::Load(&pBuffer[i + 0]), Gains0), &pBuffer[i + 0]);
			v128::Store(v128::Mul(v128::Load(&pBuffer[i + 4]), Gains1), &pBuffer[i + 4]);
		}

		// Handle remaining samples
		for (int i = nSamples8; i < nSamples; i++)
			pBuffer[i] *= m_aGains[i & 7];

		return;
	}

	// Generic scalar path for other channel counts
	for (int i = 0, c = 0; i < nSamples; i++, c++)
	{
		if (c == nChannels)
			c = 0;

		pBuffer[i] *= m_aGains[c];
	}
}
