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
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_MonoDownmix::Reset(const FAudioMixInfo&)
{
}

// ----------------------------------------------------------------
// Function:	ProcessAny
// Description: N/A
// ----------------------------------------------------------------
static void ProcessAny(float32* pMixBuffer, int nFrames, int nChannels, uint32 nChannelMask, float32 Gain)
{
	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * nChannels;
		float32 Mono = 0.0f;

		for (int c = 0; c < nChannels; c++)
		{
			if (nChannelMask & (1u << c))
				Mono += pMixBuffer[iSample + c];
		}

		Mono *= Gain;

		for (int c = 0; c < nChannels; c++)
			pMixBuffer[iSample + c] = Mono;
	}
}

// ----------------------------------------------------------------
// Function:	Process2
// Description: N/A
// ----------------------------------------------------------------
static void Process2(float32* pMixBuffer, int nFrames, uint32 nChannelMask, float32 Gain)
{
	const v128 vGain = v128::Scalar(Gain);
	const v128 ChannelMask = v128::Load(
		(nChannelMask & (1u << 0)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 1)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 0)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 1)) ? 1.0f : 0.0f
	);

	// Process 4 samples (2 frames) at a time
	int iFrame = 0;
	for (; iFrame <= nFrames - 2; iFrame += 2)
	{
		const int iSample = iFrame * 2;
		const v128 Samples = v128::Mul(v128::Load(&pMixBuffer[iSample]), ChannelMask);
		const v128 Sums = v128::HAdd(Samples, Samples); // [L0+R0, L1+R1, L0+R0, L1+R1]
		v128::Store(v128::Mul(Sums, vGain), &pMixBuffer[iSample]);
	}

	// Handle last odd frame as scalar
	if (iFrame < nFrames)
	{
		const int iSample = iFrame * 2;
		float32 Mono = 0.0f;

		if (nChannelMask & (1u << 0))
			Mono += pMixBuffer[iSample + 0];
		if (nChannelMask & (1u << 1))
			Mono += pMixBuffer[iSample + 1];

		Mono *= Gain;

		pMixBuffer[iSample + 0] = Mono;
		pMixBuffer[iSample + 1] = Mono;
	}
}

// ----------------------------------------------------------------
// Function:	Process6
// Description: N/A
// ----------------------------------------------------------------
static void Process6(float32* pMixBuffer, int nFrames, uint32 nChannelMask, float32 Gain)
{
	const v128 vGain = v128::Scalar(Gain);
	const v128 Mask0 = v128::Load(
		(nChannelMask & (1u << 0)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 1)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 2)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 3)) ? 1.0f : 0.0f
	);
	const v128 Mask1 = v128::Load(
		(nChannelMask & (1u << 4)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 5)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 0)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 1)) ? 1.0f : 0.0f
	);
	const v128 Mask2 = v128::Load(
		(nChannelMask & (1u << 2)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 3)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 4)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 5)) ? 1.0f : 0.0f
	);

	// Process 2 frames (12 samples) at a time
	int iFrame = 0;
	for (; iFrame <= nFrames - 2; iFrame += 2)
	{
		const int iSample = iFrame * 6;
		const v128 v0 = v128::Mul(v128::Load(&pMixBuffer[iSample + 0]), Mask0);
		const v128 v1 = v128::Mul(v128::Load(&pMixBuffer[iSample + 4]), Mask1);
		const v128 v2 = v128::Mul(v128::Load(&pMixBuffer[iSample + 8]), Mask2);
		const v128 ha01 = v128::HAdd(v0, v1);
		const v128 ha2  = v128::HAdd(v2, v2);
		const v128 ha = v128::HAdd(ha01, ha2);
		const v128 SumsA = v128::Shuffle1<0, 2, 0, 2>(ha);
		const v128 SumsB = v128::Shuffle1<2, 3, 2, 3>(ha01);
		const v128 Mono = v128::Mul(v128::Add(SumsA, SumsB), vGain);

		// Distribute results using fast swizzles
		v128::Store(v128::Splat<0>(Mono), &pMixBuffer[iSample + 0]);
		v128::Store(v128::Shuffle1<0, 0, 1, 1>(Mono), &pMixBuffer[iSample + 4]);
		v128::Store(v128::Splat<1>(Mono), &pMixBuffer[iSample + 8]);
	}

	// Handle last odd frame as scalar
	if (iFrame < nFrames)
	{
		const int iSample = iFrame * 6;
		float32 Mono = 0.0f;

		for (int c = 0; c < 6; c++)
		{
			if (nChannelMask & (1u << c))
				Mono += pMixBuffer[iSample + c];
		}

		Mono *= Gain;

		for (int c = 0; c < 6; c++)
			pMixBuffer[iSample + c] = Mono;
	}
}

// ----------------------------------------------------------------
// Function:	Process8
// Description: N/A
// ----------------------------------------------------------------
static void Process8(float32* pMixBuffer, int nFrames, uint32 nChannelMask, float32 Gain)
{
	const v128 vGain = v128::Scalar(Gain);
	const v128 Mask0 = v128::Load(
		(nChannelMask & (1u << 0)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 1)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 2)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 3)) ? 1.0f : 0.0f
	);
	const v128 Mask1 = v128::Load(
		(nChannelMask & (1u << 4)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 5)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 6)) ? 1.0f : 0.0f,
		(nChannelMask & (1u << 7)) ? 1.0f : 0.0f
	);

	// Process 1 frame (8 samples) at a time
	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * 8;
		const v128 v0 = v128::Mul(v128::Load(&pMixBuffer[iSample + 0]), Mask0);
		const v128 v1 = v128::Mul(v128::Load(&pMixBuffer[iSample + 4]), Mask1);
		const v128 Mono = v128::Mul(v128::HSum(v128::Add(v0, v1)), vGain);
		v128::Store(Mono, &pMixBuffer[iSample + 0]);
		v128::Store(Mono, &pMixBuffer[iSample + 4]);
	}
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Sums selected input channels to mono and writes
//				the mono result to all output channels
// ----------------------------------------------------------------
void FMixerDSP_MonoDownmix::Process(const FAudioMixInfo& Context)
{
	float32* const pMixBuffer = Context.m_pBuffer;
	const int nFrames = Context.m_nFrames;
	const int nChannels = Context.m_nChannels;

	// Count channels that contribute to the mix using popcount
	const uint32 nMixChannels = FCpu::PopCount32(m_ChannelMask & ((1u << nChannels) - 1u));
	if (nMixChannels == 0)
	{
		// No channels selected - silence output
		FMemory::Zero(pMixBuffer, nFrames * nChannels * sizeof(float32));
		return;
	}

	const float32 Gain = FMath::Rcp(float32(nMixChannels));

	if (nChannels == 2)
		Process2(pMixBuffer, nFrames, m_ChannelMask, Gain);
	else if (nChannels == 6)
		Process6(pMixBuffer, nFrames, m_ChannelMask, Gain);
	else if (nChannels == 8)
		Process8(pMixBuffer, nFrames, m_ChannelMask, Gain);
	else
		ProcessAny(pMixBuffer, nFrames, nChannels, m_ChannelMask, Gain);
}
