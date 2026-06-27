// ----------------------------------------------------------------
// File: dsp_freeverb.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/mixer/mixer.h>
#include "dsp_freeverb.h"

// Freeverb tuning constants
static constexpr float32 F_FREEVERB_ROOMSIZE_SCALE		= 0.28f;
static constexpr float32 F_FREEVERB_ROOMSIZE_OFFSET		= 0.7f;
static constexpr float32 F_FREEVERB_DAMP_SCALE			= 0.4f;
static constexpr float32 F_FREEVERB_FIXED_GAIN			= 0.015f;
static constexpr float32 F_FREEVERB_ALLPASS_FEEDBACK	= 0.5f;
static constexpr float32 F_FREEVERB_REFERENCE_RATE		= 44100.0f;

// Presets																			Room   Damp   Wet    Dry    Width
const FMixerDSP_Freeverb::LParameters FMixerDSP_Freeverb::ms_PresetSmallRoom	= { 0.2f,  0.8f,  0.25f, 1.0f,  0.7f };
const FMixerDSP_Freeverb::LParameters FMixerDSP_Freeverb::ms_PresetMediumRoom	= { 0.5f,  0.5f,  0.3f,  1.0f,  0.8f };
const FMixerDSP_Freeverb::LParameters FMixerDSP_Freeverb::ms_PresetLargeHall	= { 0.8f,  0.3f,  0.35f, 1.0f,  1.0f };
const FMixerDSP_Freeverb::LParameters FMixerDSP_Freeverb::ms_PresetCathedral	= { 0.95f, 0.15f, 0.4f,  0.8f,  1.0f };
const FMixerDSP_Freeverb::LParameters FMixerDSP_Freeverb::ms_PresetPlate		= { 0.6f,  0.7f,  0.35f, 1.0f,  0.5f };

// ----------------------------------------------------------------
// Function:	FMixerDSP_Freeverb
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_Freeverb::FMixerDSP_Freeverb()
	: m_CombFeedback(v128::Zero())
	, m_CombDamp1(v128::Zero())
	, m_CombDamp2(v128::Zero())
	, m_Wet1(0.0f)
	, m_Wet2(0.0f)
	, m_SampleRate(0)
	, m_Parameters{ 0.5f, 0.5f, 0.3f, 1.0f, 1.0f }
{
	FMemory::Zero(m_aCombGroups);
	FMemory::Zero(m_aAllpasses);

	RecalculateCoefficients();
}

// ----------------------------------------------------------------
// Function:	~FMixerDSP_Freeverb
// Description:	N/A
// ----------------------------------------------------------------
FMixerDSP_Freeverb::~FMixerDSP_Freeverb()
{
	FreeBuffers();
}

// ----------------------------------------------------------------
// Function:	ApplyParameters
// Description:	Apply all parameters from a parameters struct.
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::ApplyParameters(const LParameters& Parameters)
{
	m_Parameters.m_RoomSize = FClamp01(Parameters.m_RoomSize);
	m_Parameters.m_Damping = FClamp01(Parameters.m_Damping);
	m_Parameters.m_Wet = FClamp01(Parameters.m_Wet);
	m_Parameters.m_Dry = FClamp01(Parameters.m_Dry);
	m_Parameters.m_Width = FClamp01(Parameters.m_Width);

	RecalculateCoefficients();
}

// ----------------------------------------------------------------
// Function:	RecalculateCoefficients
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::RecalculateCoefficients()
{
	const float32 Feedback = m_Parameters.m_RoomSize * F_FREEVERB_ROOMSIZE_SCALE + F_FREEVERB_ROOMSIZE_OFFSET;
	const float32 Damp1 = m_Parameters.m_Damping * F_FREEVERB_DAMP_SCALE;
	const float32 Damp2 = 1.0f - Damp1;

	m_CombFeedback = v128::Scalar(Feedback);
	m_CombDamp1 = v128::Scalar(Damp1);
	m_CombDamp2 = v128::Scalar(Damp2);

	m_Wet1 = m_Parameters.m_Wet * (m_Parameters.m_Width * 0.5f + 0.5f);
	m_Wet2 = m_Parameters.m_Wet * ((1.0f - m_Parameters.m_Width) * 0.5f);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::Reset(const FAudioMixInfo& Context)
{
	m_SampleRate = Context.m_SampleRate;

	FreeBuffers();
	AllocateBuffers();
	ClearBuffers();
	RecalculateCoefficients();
}

// ----------------------------------------------------------------
// Function:	AllocateBuffers
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::AllocateBuffers()
{
	F_ASSERT(m_SampleRate > 0);

	const float32 RateScale = float32(m_SampleRate) / F_FREEVERB_REFERENCE_RATE;

	// Allocate comb filter buffers for both channels
	for (int iChannel = 0; iChannel < 2; iChannel++)
	{
		const int Spread = iChannel * ms_StereoSpread;

		for (int iGroup = 0; iGroup < 2; iGroup++)
		{
			LCombGroup& rGroup = m_aCombGroups[iChannel][iGroup];

			for (int i = 0; i < 4; i++)
			{
				const int iComb = iGroup * 4 + i;
				const int Length = int((ms_aCombDelays[iComb] + Spread) * RateScale);

				rGroup.m_aLengths[i] = Length;
				rGroup.m_aIndices[i] = 0;
				rGroup.m_apBuffers[i] = (float32*)FMemory::AllocAligned(Length * sizeof(float32), 16);
			}
		}
	}

	// Allocate allpass filter buffers for both channels
	for (int iChannel = 0; iChannel < 2; iChannel++)
	{
		const int Spread = iChannel * ms_StereoSpread;

		for (int i = 0; i < ms_nAllpassFilters; i++)
		{
			const int Length = (int)((ms_aAllpassDelays[i] + Spread) * RateScale);

			m_aAllpasses[iChannel][i].m_Length = Length;
			m_aAllpasses[iChannel][i].m_Index = 0;
			m_aAllpasses[iChannel][i].m_pBuffer = (float32*)FMemory::AllocAligned(Length * sizeof(float32), 16);
		}
	}
}

// ----------------------------------------------------------------
// Function:	FreeBuffers
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::FreeBuffers()
{
	for (int iChannel = 0; iChannel < 2; iChannel++)
	{
		for (int iGroup = 0; iGroup < 2; iGroup++)
		{
			LCombGroup& rGroup = m_aCombGroups[iChannel][iGroup];
			for (int i = 0; i < 4; i++)
			{
				if (rGroup.m_apBuffers[i])
				{
					FMemory::FreeAligned(rGroup.m_apBuffers[i]);
					rGroup.m_apBuffers[i] = nullptr;
				}
			}
		}

		for (int i = 0; i < ms_nAllpassFilters; i++)
		{
			if (m_aAllpasses[iChannel][i].m_pBuffer)
			{
				FMemory::FreeAligned(m_aAllpasses[iChannel][i].m_pBuffer);
				m_aAllpasses[iChannel][i].m_pBuffer = nullptr;
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	ClearBuffers
// Description:	N/A
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::ClearBuffers()
{
	for (int iChannel = 0; iChannel < 2; iChannel++)
	{
		for (int iGroup = 0; iGroup < 2; iGroup++)
		{
			LCombGroup& rGroup = m_aCombGroups[iChannel][iGroup];
			for (int i = 0; i < 4; i++)
			{
				FMemory::Zero(rGroup.m_apBuffers[i], rGroup.m_aLengths[i] * sizeof(float32));
				rGroup.m_aFilterStore[i] = 0.0f;
			}
		}

		for (int i = 0; i < ms_nAllpassFilters; i++)
			FMemory::Zero(m_aAllpasses[iChannel][i].m_pBuffer, m_aAllpasses[iChannel][i].m_Length * sizeof(float32));
	}
}

// ----------------------------------------------------------------
// Function:	ProcessCombGroup
// Description:	Process 4 parallel comb filters using v128 SIMD
//				for a given channel and group. Each comb filter is a
//				lowpass-feedback comb:
//				  output = buffer[index]
//				  filterStore = output * damp2 + filterStore * damp1
//				  buffer[index] = input + filterStore * feedback
//				  index = (index + 1) % length
//				The 4 combs have different delay lengths so we must
//				do scalar index wrapping, but the filter arithmetic
//				is fully vectorized.
// ----------------------------------------------------------------
v128 FMixerDSP_Freeverb::ProcessCombGroup(int iChannel, int iGroup, float32 Input)
{
	LCombGroup& rGroup = m_aCombGroups[iChannel][iGroup];

	// Gather outputs from 4 delay lines
	alignas(16) float32 aOutputs[4];
	for (int i = 0; i < 4; i++)
		aOutputs[i] = rGroup.m_apBuffers[i][rGroup.m_aIndices[i]];

	const v128 vOutput = v128::Load(aOutputs);
	const v128 vFilterStore = v128::Load(rGroup.m_aFilterStore);
	const v128 vInput = v128::Scalar(Input);

	// Lowpass filter: filterStore = output * damp2 + filterStore * damp1
	const v128 vNewFilterStore = v128::MulAdd(vFilterStore, m_CombDamp1, v128::Mul(vOutput, m_CombDamp2));

	// Write back: buffer[index] = input + filterStore * feedback
	const v128 vWrite = v128::MulAdd(vNewFilterStore, m_CombFeedback, vInput);

	// Store updated filter state
	v128::Store(vNewFilterStore, rGroup.m_aFilterStore);

	// Scatter write values back to delay lines and advance indices
	alignas(16) float32 aWriteValues[4];
	v128::Store(vWrite, aWriteValues);

	for (int i = 0; i < 4; i++)
	{
		rGroup.m_apBuffers[i][rGroup.m_aIndices[i]] = aWriteValues[i];

		if (++rGroup.m_aIndices[i] >= rGroup.m_aLengths[i])
			rGroup.m_aIndices[i] = 0;
	}

	return vOutput;
}

// ----------------------------------------------------------------
// Function:	ProcessAllpassChain
// Description:	Process 4 allpass filters in series (scalar).
//				Each allpass: output = -input + buffer[index]
//				              buffer[index] = input + output * feedback
// ----------------------------------------------------------------
float32 FMixerDSP_Freeverb::ProcessAllpassChain(float32 Input, int iChannel)
{
	float32 Output = Input;

	for (int i = 0; i < ms_nAllpassFilters; i++)
	{
		LAllpass& rAP = m_aAllpasses[iChannel][i];
		const float32 Buffered = rAP.m_pBuffer[rAP.m_Index];
		const float32 Temp = -Output + Buffered;
		rAP.m_pBuffer[rAP.m_Index] = Output + Buffered * F_FREEVERB_ALLPASS_FEEDBACK;
		Output = Temp;

		if (++rAP.m_Index >= rAP.m_Length)
			rAP.m_Index = 0;
	}

	return Output;
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Process interleaved stereo buffer. For mono input,
//				the signal is summed to mono before reverb, then
//				stereo-widened on output using wet1/wet2 crossfeed.
// ----------------------------------------------------------------
void FMixerDSP_Freeverb::Process(const FAudioMixInfo& Context)
{
	float32* pBuffer = Context.m_pBuffer;
	const int nFrames = Context.m_nFrames;
	const int nChannels = Context.m_nChannels;
	const float32 Dry = m_Parameters.m_Dry;
	const float32 Wet1 = m_Wet1;
	const float32 Wet2 = m_Wet2;

	// Number of channels that contribute to the mono reverb input (excludes LFE)
	const int nMixChannels = nChannels > F_AUDIO_CHANNEL_LFE ? nChannels - 1 : nChannels;
	const float32 InputGain = F_FREEVERB_FIXED_GAIN / float32(nMixChannels);

	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * nChannels;

		// Sum input to mono. LFE is excluded because it carries directed
		// low-frequency content that should not feed the reverb.
		float32 MonoInput = 0.0f;
		for (int iChannel = 0; iChannel < nChannels; iChannel++)
		{
			if (iChannel == F_AUDIO_CHANNEL_LFE)
				continue;
			MonoInput += pBuffer[iSample + iChannel];
		}
		MonoInput *= InputGain;

		// Process 8 comb filters in 2 groups of 4 (left channel)
		const v128 CombOutL0 = ProcessCombGroup(0, 0, MonoInput);
		const v128 CombOutL1 = ProcessCombGroup(0, 1, MonoInput);

		// Sum comb outputs: horizontal sum of both groups
		const v128 CombSumL = v128::Add(CombOutL0, CombOutL1);
		const float32 LeftCombSum = v128::Extract<0>(v128::HSum(CombSumL));

		// Process allpass chain for left channel
		const float32 LeftOut = ProcessAllpassChain(LeftCombSum, 0);

		// Right channel: same SIMD path with stereo-spread delay lines
		float32 RightOut = LeftOut;
		if (nChannels >= 2)
		{
			const v128 CombOutR0 = ProcessCombGroup(1, 0, MonoInput);
			const v128 CombOutR1 = ProcessCombGroup(1, 1, MonoInput);
			const v128 CombSumR = v128::Add(CombOutR0, CombOutR1);
			const float32 RightCombSum = v128::Extract<0>(v128::HSum(CombSumR));
			RightOut = ProcessAllpassChain(RightCombSum, 1);
		}

		// Mix dry and wet signals
		// Wet signal goes to front L/R and surround channels (RL, RR, SL, SR).
		// Center and LFE receive dry signal only.
		if (nChannels >= 2)
		{
			// Front left/right with stereo width crossfeed
			const float32 DryL = pBuffer[iSample + F_AUDIO_CHANNEL_L];
			const float32 DryR = pBuffer[iSample + F_AUDIO_CHANNEL_R];
			pBuffer[iSample + F_AUDIO_CHANNEL_L] = DryL * Dry + LeftOut * Wet1 + RightOut * Wet2;
			pBuffer[iSample + F_AUDIO_CHANNEL_R] = DryR * Dry + RightOut * Wet1 + LeftOut * Wet2;

			// Center and LFE: dry only
			for (int c = F_AUDIO_CHANNEL_C; c <= F_AUDIO_CHANNEL_LFE && c < nChannels; c++)
				pBuffer[iSample + c] *= Dry;

			// Rear and side channels: wet with stereo width crossfeed
			for (int c = F_AUDIO_CHANNEL_RL; c < nChannels; c++)
			{
				const float32 DryCh = pBuffer[iSample + c];
				const bool bLeftSide = (c & 1) == 0;
				if (bLeftSide)
					pBuffer[iSample + c] = DryCh * Dry + LeftOut * Wet1 + RightOut * Wet2;
				else
					pBuffer[iSample + c] = DryCh * Dry + RightOut * Wet1 + LeftOut * Wet2;
			}
		}
		else
		{
			pBuffer[iSample] = pBuffer[iSample] * Dry + LeftOut * Wet1;
		}
	}
}
