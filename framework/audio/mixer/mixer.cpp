// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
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
	FMemory::Zero(m_Context);

	m_SampleRateFactor = 0;
	m_bClipDetection = false;
	m_bClipStatus = false;

#ifdef F_ENABLE_PROFILE
	m_ProfileCounter  = 0;
#endif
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
void FMixer::Initialize(int nChannels, int SampleRate)
{
	F_ASSERT(nChannels == 2);

	m_MasterSubmixVoice.Reset(new FSubmixVoice);

	m_Context.m_nChannels = nChannels;
	m_Context.m_SampleRate = SampleRate;
	m_Context.m_SampleRateRcp = (uint64(1) << (F_MIXER_FRACTION_BITS + F_MIXER_SAMPLE_RATE_RCP_BITS)) / SampleRate;
	m_Context.m_EnvelopeFollower.Initialize(SampleRate, 1.0f / 32.0f);
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FMixer::Mix(fp32* pBuffer, int nFrames)
{
	const int nSamples = nFrames * m_Context.m_nChannels;
	const fp32* pBufferEnd = pBuffer + nSamples;

#ifdef F_ENABLE_PROFILE
	const auto StartTime = FSystem::GetPerformanceCounter();
#endif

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

#ifdef F_ENABLE_PROFILE
	const auto ElapsedTime = FSystem::GetPerformanceCounter() - StartTime;
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_ProfileCounter = (m_ProfileCounter*63 + ElapsedTime) >> 6;
#endif
}

#ifdef F_ENABLE_PROFILE
// ----------------------------------------------------------------
// Function:	GetProfileCounter
// Description: N/A
// ----------------------------------------------------------------
uint64 FMixer::GetProfileCounter() const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	return m_ProfileCounter;
}
#endif
