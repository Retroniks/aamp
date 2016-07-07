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
FMixer::FMixer()
{
	m_SampleRateFactor = 0;
	m_SampleRate = 0;
	m_nChannels = 0;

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

	m_nChannels = nChannels;
	m_SampleRate = SampleRate;
	m_MasterSubmixVoice.Reset(new FSubmixVoice(nullptr, SampleRate));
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

#ifdef F_ENABLE_PROFILE
	const auto StartTime = FSystem::GetPerformanceCounter();
#endif

	// Make silence
	FMemory::Zero(pBuffer, sizeof(*pBuffer) * nSamples);

	// Mix master voice
	m_MasterSubmixVoice->Mix(pBuffer, nFrames, nSamples, m_nChannels, true);

#ifdef F_ENABLE_PROFILE
	const auto ElapsedTime = FSystem::GetPerformanceCounter() - StartTime;
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_ProfileCounter = (m_ProfileCounter*63 + ElapsedTime) >> 6;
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
	return new FSubmixVoice(&rSend, m_SampleRate);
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
