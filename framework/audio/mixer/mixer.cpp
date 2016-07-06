// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "mixer.h"
#include "voice.h"

// ----------------------------------------------------------------
// Function:	FMixer
// Description: N/A
// ----------------------------------------------------------------
FMixer::FMixer() : m_MasterSubmixVoice(nullptr)
{
	m_pCallback = nullptr;
	m_SampleRateFactor = 0;
	m_SampleRate = 0;
	m_nChannels = 0;

#ifdef F_ENABLE_PROFILE
	m_ProfileMixCounter  = 0;
	m_ProfileCallbackCounter  = 0;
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

	m_nChannels = nChannels;
	m_SampleRate = SampleRate;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FMixer::Mix(fp32* pBuffer, int nFrames)
{
	const int nSamples = nFrames * m_nChannels;

	F_ASSERT_ALIGNED_16(pBuffer);
	F_ASSERT_ALIGNED_16(nSamples);
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	// Render music
	if (m_pCallback)
	{
#ifdef F_ENABLE_PROFILE
		const auto StartTime = FSystem::GetPerformanceCounter();
#endif

		const bool bUpdateProfile = m_pCallback->MixCallback(nFrames, m_SampleRate);

#ifdef F_ENABLE_PROFILE
		if (bUpdateProfile)
		{
			const auto ElapsedTime = FSystem::GetPerformanceCounter() - StartTime;
			m_ProfileCallbackCounter = (m_ProfileCallbackCounter*63 + ElapsedTime) >> 6;
		}
#endif
	}

#ifdef F_ENABLE_PROFILE
	const auto StartTime = FSystem::GetPerformanceCounter();
#endif

	// Make silence
	FMemory::Zero(pBuffer, sizeof(*pBuffer) * nSamples);

	// Mix master voice
	m_MasterSubmixVoice.Mix(pBuffer, nFrames, nSamples, m_nChannels, true);

#ifdef F_ENABLE_PROFILE
	const auto ElapsedTime = FSystem::GetPerformanceCounter() - StartTime;
	m_ProfileMixCounter = (m_ProfileMixCounter*63 + ElapsedTime) >> 6;
#endif
}

// ----------------------------------------------------------------
// Function:	CreateVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice* FMixer::CreateVoice(FSubmixVoice& rSend)
{
	F_ASSERT(m_SampleRate > 0);
	return new FVoice(&rSend, m_SampleRate);
}

// ----------------------------------------------------------------
// Function:	CreateSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice* FMixer::CreateSubmixVoice(FSubmixVoice& rSend)
{
	F_ASSERT(m_SampleRate > 0);
	return new FSubmixVoice(&rSend);
}

// ----------------------------------------------------------------
// Function:	SetCallback
// Description: N/A
// ----------------------------------------------------------------
void FMixer::SetCallback(FMixerCallback* pMusicCallback)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_pCallback = pMusicCallback;
}

#ifdef F_ENABLE_PROFILE
// ----------------------------------------------------------------
// Function:	GetProfileData
// Description: N/A
// ----------------------------------------------------------------
void FMixer::GetProfileData(uint64& rMixCounter, uint64& rCallbackCounter) const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	rMixCounter = m_ProfileMixCounter;
	rCallbackCounter = m_ProfileCallbackCounter;
}
#endif
