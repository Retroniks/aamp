// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "submixvoice.h"
#include "voice.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FMixer
// Description: N/A
// ----------------------------------------------------------------
FMixer::FMixer()
{
	m_SampleRateFactor = 0;
	m_bClipDetection = false;
	m_bClipStatus = false;
}

// ----------------------------------------------------------------
// Function:	~FMixer
// Description: N/A
// ----------------------------------------------------------------
FMixer::~FMixer()
{
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void FMixer::Initialize(uint nChannels, uint SampleRate)
{
	F_ASSERT(nChannels == 2);

	m_MasterSubmixVoice.Reset(new FSubmixVoice);

	m_Context.m_nChannels = nChannels;
	m_Context.m_SampleRate = SampleRate;
	m_Context.m_SampleRateRcp = (uint64(1) << (F_MIXER_FRACTION_BITS + F_MIXER_SAMPLE_RATE_RCP_BITS)) / SampleRate;
	m_Context.m_MeanSquareFollower.Initialize(SampleRate, 1.0f / 192.0f, 1.0f / 32.0f);

	for (auto& DSPWeakPtr : m_RegisteredDSP)
	{
		if (auto DSP = DSPWeakPtr.Lock())
			DSP->Reset(m_Context);
	}
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FMixer::Mix(fp32* pBuffer, uint nFrames)
{
	const uint nSamples = nFrames * m_Context.m_nChannels;
	const fp32* pBufferEnd = pBuffer + nSamples;

	// Make silence
	FMemory::Zero(pBuffer, sizeof(*pBuffer) * nSamples);

	// Mix master voice
	m_Context.m_pBuffer = pBuffer;
	m_Context.m_nFrames = nFrames;
	m_Context.m_nSamples = nSamples;
	m_MasterSubmixVoice->Mix(m_Context, true);

	// Clip signal
	if (m_bClipDetection)
	{
		bool bClipStatus = false;
		while (pBuffer < pBufferEnd)
		{
			fp32 Sample = *pBuffer;
			if (Sample > 1.0f)
			{
				Sample = 1.0f;
				bClipStatus = true;
			}
			else if (Sample < -1.0f)
			{
				Sample = -1.0f;
				bClipStatus = true;
			}

			*pBuffer++ = Sample;
		}

		m_bClipStatus |= bClipStatus;
	}
	else
	{
		while (pBuffer < pBufferEnd)
		{
			fp32 Sample = *pBuffer;
			if (Sample > 1.0f)
				Sample = 1.0f;
			else if (Sample < -1.0f)
				Sample = -1.0f;

			*pBuffer++ = Sample;
		}
	}
}

// ----------------------------------------------------------------
// Class:		RegisterDSP
// Description: N/A
// ----------------------------------------------------------------
void FMixer::RegisterDSP(const FSharedPtr<FMixerDSP>& DSP)
{
	if (m_RegisteredDSP.Find(DSP) == F_ARRAY_INVALID_POSITION)
	{
		m_RegisteredDSP.PushBack(DSP);
		DSP->Reset(m_Context);
	}
}
