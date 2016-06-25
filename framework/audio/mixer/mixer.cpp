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
	m_pMusicCallback = nullptr;
	m_SampleRateFactor = 0;
	m_SampleRate = 0;
	m_nChannels = 0;

#ifdef F_ENABLE_PROFILE
	m_ProfileMixCounter  = 0;
	m_ProfileMusicCounter  = 0;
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
	m_MusicCounter = 0;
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
	if (m_pMusicCallback)
	{
		// Sample Rate -> BPM conversion
		m_MusicCounter += nFrames * m_pMusicCallback->GetTempo() << 1;

		if (m_MusicCounter >= m_SampleRate * 5)
		{
			m_MusicCounter -= m_SampleRate * 5;

#ifdef F_ENABLE_PROFILE
			const auto StartTime = FSystem::GetPerformanceCounter();
#endif

			m_pMusicCallback->RenderTick();

#ifdef F_ENABLE_PROFILE
			const auto ElapsedTime = FSystem::GetPerformanceCounter() - StartTime;
			m_ProfileMusicCounter = (m_ProfileMusicCounter*63 + ElapsedTime) >> 6;
#endif
		}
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
// Function:	SetMusicCallback
// Description: N/A
// ----------------------------------------------------------------
void FMixer::SetMusicCallback(FMusicCallback* pMusicCallback)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_MusicCounter = 0;
	m_pMusicCallback = pMusicCallback;
}

#ifdef F_ENABLE_PROFILE
// ----------------------------------------------------------------
// Function:	GetProfileData
// Description: N/A
// ----------------------------------------------------------------
void FMixer::GetProfileData(uint64& rMixCounter, uint64& rMusicCounter) const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	rMixCounter = m_ProfileMixCounter;
	rMusicCounter = m_ProfileMusicCounter;
}
#endif
