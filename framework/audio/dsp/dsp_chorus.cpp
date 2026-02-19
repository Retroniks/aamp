// ----------------------------------------------------------------
// File: dsp_chorus.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/mixer/mixer.h>
#include "dsp_chorus.h"

static constexpr float32 F_CHORUS_STEREO_PHASE = 0.25f;	// 90 degrees phase offset

// ----------------------------------------------------------------
// Function:	FMixerDSP_Chorus
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_Chorus::FMixerDSP_Chorus()
	: m_LFOPhaseIncrement(0.0f)
	, m_DelayBufferSize(0)
	, m_WriteIndex(0)
	, m_DelaySamples(0.0f)
	, m_DepthSamples(0.0f)
	, m_SampleRate(0)
	, m_Parameters{ 25.0f, 5.0f, 0.25f, 0.2f, 0.4f, 1.0f }
{
	m_pDelayBuffers[0] = nullptr;
	m_pDelayBuffers[1] = nullptr;

	m_aLFOPhase[0] = 0.0f;
	m_aLFOPhase[1] = F_CHORUS_STEREO_PHASE;	// 90 degree phase offset for stereo width

	// Build sine table normalized to [-1, 1]
	for (int i = 0; i < ms_SinTableSize; i++)
		m_aSinTable[i] = FMath::Sin(FMath::Numbers<float32>::PI_TWO * float32(i) / float32(ms_SinTableSize));
}

// ----------------------------------------------------------------
// Function:	~FMixerDSP_Chorus
// Description: N/A
// ----------------------------------------------------------------
FMixerDSP_Chorus::~FMixerDSP_Chorus()
{
	FreeBuffers();
}

// ----------------------------------------------------------------
// Function:	ApplyParameters
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chorus::ApplyParameters(const LParameters& Parameters)
{
	F_ASSERT(Parameters.m_DelayMs > 0.0f);
	F_ASSERT(Parameters.m_DepthMs > 0.0f);
	F_ASSERT(Parameters.m_DepthMs < Parameters.m_DelayMs);
	F_ASSERT(Parameters.m_RateHz > 0.0f);
	F_ASSERT(Parameters.m_Feedback >= 0.0f && Parameters.m_Feedback < 1.0f);

	m_Parameters = Parameters;
	m_Parameters.m_Wet = FClamp01(Parameters.m_Wet);
	m_Parameters.m_Dry = FClamp01(Parameters.m_Dry);

	if (m_SampleRate > 0)
	{
		const int RequiredSize = int(((m_Parameters.m_DelayMs + m_Parameters.m_DepthMs) / 1000.0f) * float32(m_SampleRate)) + 2;

		if (RequiredSize > m_DelayBufferSize)
		{
			m_DelayBufferSize = RequiredSize;
			m_WriteIndex = 0;
			m_aLFOPhase[0] = 0.0f;
			m_aLFOPhase[1] = F_CHORUS_STEREO_PHASE;

			AllocateBuffers();
		}

		m_DelaySamples = (m_Parameters.m_DelayMs / 1000.0f) * float32(m_SampleRate);
		m_DepthSamples = (m_Parameters.m_DepthMs / 1000.0f) * float32(m_SampleRate);

		RecalculateLFO();
	}
}

// ----------------------------------------------------------------
// Function:	RecalculateLFO
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chorus::RecalculateLFO()
{
	F_ASSERT(m_SampleRate > 0);
	m_LFOPhaseIncrement = m_Parameters.m_RateHz / float32(m_SampleRate);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chorus::Reset(const FAudioMixInfo& Context)
{
	m_SampleRate = Context.m_SampleRate;
	m_DelayBufferSize = int(((m_Parameters.m_DelayMs + m_Parameters.m_DepthMs) / 1000.0f) * float32(m_SampleRate)) + 2;

	AllocateBuffers();

	// Reset write index and LFO phases
	m_WriteIndex = 0;
	m_aLFOPhase[0] = 0.0f;
	m_aLFOPhase[1] = F_CHORUS_STEREO_PHASE;

	// Recalculate derived parameters
	m_DelaySamples = (m_Parameters.m_DelayMs / 1000.0f) * float32(m_SampleRate);
	m_DepthSamples = (m_Parameters.m_DepthMs / 1000.0f) * float32(m_SampleRate);

	RecalculateLFO();
}

// ----------------------------------------------------------------
// Function:	AllocateBuffers
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chorus::AllocateBuffers()
{
	F_ASSERT(m_DelayBufferSize > 0);

	FreeBuffers();

	for (int iChannel = 0; iChannel < 2; iChannel++)
	{
		m_pDelayBuffers[iChannel] = (float32*)FMemory::AllocAligned(m_DelayBufferSize * sizeof(float32), 16);
		FMemory::Zero(m_pDelayBuffers[iChannel], m_DelayBufferSize * sizeof(float32));
	}
}

// ----------------------------------------------------------------
// Function:	FreeBuffers
// Description: N/A
// ----------------------------------------------------------------
void FMixerDSP_Chorus::FreeBuffers()
{
	for (int iChannel = 0; iChannel < 2; iChannel++)
	{
		if (m_pDelayBuffers[iChannel])
		{
			FMemory::FreeAligned(m_pDelayBuffers[iChannel]);
			m_pDelayBuffers[iChannel] = nullptr;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Process
// Description:	Process interleaved stereo buffer with chorus effect.
//				Uses linear interpolation for smooth delay modulation.
// ----------------------------------------------------------------
void FMixerDSP_Chorus::Process(const FAudioMixInfo& Context)
{
	float32* F_RESTRICT pBuffer = Context.m_pBuffer;
	const int nFrames = Context.m_nFrames;
	const int nChannels = Context.m_nChannels;
    const int DelayBufferSize = m_DelayBufferSize;

	F_ASSERT(nChannels >= 2 && DelayBufferSize > 0 && m_pDelayBuffers[0] != nullptr);

	const float32 Wet = m_Parameters.m_Wet;
	const float32 Dry = m_Parameters.m_Dry;
	const float32 Feedback = m_Parameters.m_Feedback;
	const float32 DelaySamples = m_DelaySamples;
	const float32 DepthSamples = m_DepthSamples;
	const float32 PhaseInc = m_LFOPhaseIncrement;

	// Verify buffer is large enough for max modulated delay + interpolation neighbor
	F_ASSERT(DelayBufferSize > int(DelaySamples + DepthSamples) + 1);

	for (int iFrame = 0; iFrame < nFrames; iFrame++)
	{
		const int iSample = iFrame * nChannels;

		// Process each channel
		for (int iChannel = 0; iChannel < 2; iChannel++)
		{
			const float32 Input = pBuffer[iSample + iChannel];

			// Read LFO value from sine table with linear interpolation
			const float32 PhaseFloat = m_aLFOPhase[iChannel] * float32(ms_SinTableSize);
			const int PhaseInt = int(PhaseFloat);
			const int Index0 = PhaseInt & (ms_SinTableSize - 1); 
			const int Index1 = (Index0 + 1) & (ms_SinTableSize - 1);

			// Calculate LFO and modulated delay time
			const float32 LFO = FMath::Lerp(m_aSinTable[Index0], m_aSinTable[Index1], PhaseFloat - float32(PhaseInt));
			const float32 ModulatedDelay = DelaySamples + LFO * DepthSamples;

			// Calculate read position with linear interpolation
			const float32 ReadPosFloat = float32(m_WriteIndex) - ModulatedDelay;
			const float32 ReadPosFloor = FMath::Floor(ReadPosFloat);
			const float32 ReadFrac = ReadPosFloat - ReadPosFloor;

			int ReadPos0 = int(ReadPosFloor);
			if (ReadPos0 < 0)
				ReadPos0 += DelayBufferSize;

			int ReadPos1 = ReadPos0 + 1;
            if (ReadPos1 >= DelayBufferSize)
                ReadPos1 = 0;

			// Read delayed sample with linear interpolation and mix
			const float32 DelayedSample = FMath::Lerp(m_pDelayBuffers[iChannel][ReadPos0], m_pDelayBuffers[iChannel][ReadPos1], ReadFrac);
			const float32 Output = Dry * Input + Wet * DelayedSample;

			// Write to delay buffer + feedback
			m_pDelayBuffers[iChannel][m_WriteIndex] = Input + DelayedSample * Feedback;

			// Write output
			pBuffer[iSample + iChannel] = Output;

			// Advance LFO phase
			m_aLFOPhase[iChannel] = FMath::Frac(m_aLFOPhase[iChannel] + PhaseInc);
		}

		// Advance write index
		if (++m_WriteIndex >= DelayBufferSize)
			m_WriteIndex = 0;
	}
}
