// ----------------------------------------------------------------
// File: dsp_monodownmix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/audio/base/audioconstants.h>
#include <framework/audio/base/mixer/mixer.h>
#include "dsp_monodownmix.h"

// ----------------------------------------------------------------
// Function:	Constructor
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_MonoDownmix::FMixerDSP_MonoDownmix()
{
	// Default: include all channels except LFE
	m_nChannelMask = ~(1u << F_AUDIO_CHANNEL_LFE);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_MonoDownmix::Reset(const FAudioMixInfo&)
{
	// No state to reset
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Sums selected input channels to mono, then writes
//				the mono result to all output channels.
// ----------------------------------------------------------------
void FMixerDSP_MonoDownmix::Process(const FAudioMixInfo& Context)
{
	float32* const pBuffer = Context.m_pBuffer;
	const int nFrames = Context.m_nFrames;
	const int nChannels = Context.m_nChannels;

	// Count channels that contribute to the mix using popcount
	const uint32 nMask = m_nChannelMask & ((1u << nChannels) - 1u);
	const int nMixChannels = int(FCpu::PopCount32(nMask));

	if (nMixChannels == 0)
	{
		// No channels selected - silence output
		FMemory::Zero(pBuffer, nFrames * nChannels * sizeof(float32));
		return;
	}

	const float32 Gain = 1.0f / float32(nMixChannels);

	// Fast path for stereo using v128
	if (nChannels == 2)
	{
		const float32 MaskL = (m_nChannelMask & (1u << 0)) ? 1.0f : 0.0f;
		const float32 MaskR = (m_nChannelMask & (1u << 1)) ? 1.0f : 0.0f;
		const v128 ChannelMask = v128::Load(MaskL, MaskR, MaskL, MaskR);
		const v128 GainVec = v128::Scalar(Gain);

		// Process 4 samples (2 frames) at a time
		for (int iFrame = 0; iFrame < nFrames; iFrame += 2)
		{
			if (iFrame + 1 < nFrames)
			{
				const int iSample = iFrame * 2;
				// Load [L0, R0, L1, R1], mask, then horizontal add pairs
				v128 Samples = v128::Load(&pBuffer[iSample]);
				Samples = v128::Mul(Samples, ChannelMask);
				const v128 Sums = v128::HAdd(Samples, Samples); // [L0+R0, L1+R1, L0+R0, L1+R1]
				const v128 Result = v128::Mul(Sums, GainVec);
				v128::Store(Result, &pBuffer[iSample]);
			}
			else
			{
				// Handle last frame
				const int iSample = iFrame * 2;
				float32 Mono = 0.0f;
				for (int c = 0; c < 2; c++)
				{
					if (m_nChannelMask & (1u << c))
						Mono += pBuffer[iSample + c];
				}
				Mono *= Gain;
				pBuffer[iSample + 0] = Mono;
				pBuffer[iSample + 1] = Mono;
			}
		}

		return;
	}

	// Fast path for quad (4ch) using v128
	if (nChannels == 4)
	{
		const float32 Mask0 = (m_nChannelMask & (1u << 0)) ? 1.0f : 0.0f;
		const float32 Mask1 = (m_nChannelMask & (1u << 1)) ? 1.0f : 0.0f;
		const float32 Mask2 = (m_nChannelMask & (1u << 2)) ? 1.0f : 0.0f;
		const float32 Mask3 = (m_nChannelMask & (1u << 3)) ? 1.0f : 0.0f;
		const v128 ChannelMask = v128::Load(Mask0, Mask1, Mask2, Mask3);
		const v128 GainVec = v128::Scalar(Gain);

		// Process 4 samples (1 frame) at a time
		for (int iFrame = 0; iFrame < nFrames; iFrame++)
		{
			const int iSample = iFrame * 4;
			// Load [C0, C1, C2, C3], mask, then horizontal sum
			v128 Samples = v128::Load(&pBuffer[iSample]);
			Samples = v128::Mul(Samples, ChannelMask);
			const v128 Sum = v128::HSum(Samples); // [C0+C1+C2+C3, ...]
			const v128 Result = v128::Mul(Sum, GainVec);
			v128::Store(Result, &pBuffer[iSample]);
		}

		return;
	}

	// Generic scalar path for other channel counts
	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * nChannels;

		// Sum selected channels to mono
		float32 Mono = 0.0f;
		for (int c = 0; c < nChannels; c++)
		{
			if (m_nChannelMask & (1u << c))
				Mono += pBuffer[iSample + c];
		}
		Mono *= Gain;

		// Write mono result to all channels
		for (int c = 0; c < nChannels; c++)
			pBuffer[iSample + c] = Mono;
	}
}

// ----------------------------------------------------------------
// Function:	SetChannelMask
// Description:	Sets which channels to include in the mono mix.
//				Bit N set = include channel N.
// ----------------------------------------------------------------
void FMixerDSP_MonoDownmix::SetChannelMask(uint32 nMask)
{
	m_nChannelMask = nMask;
}

// ----------------------------------------------------------------
// Function:	GetChannelMask
// Description:	Returns the current channel mask.
// ----------------------------------------------------------------
uint32 FMixerDSP_MonoDownmix::GetChannelMask() const
{
	return m_nChannelMask;
}
