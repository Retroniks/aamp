// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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
void FMixer::Initialize(int nFrames, int nChannels, int SampleRate)
{
	F_ASSERT(nChannels == 2);

	m_nChannels = nChannels;
	m_SampleRate = SampleRate;
	m_MusicCounter = 0;
	m_MixBuffer.SetNum(nFrames * nChannels);
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
const int32* FMixer::Mix(int nFrames)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	const int nSamples = nFrames * m_nChannels;
	F_ASSERT(nSamples <= m_MixBuffer.GetNum());

	int32* pMixBuffer = m_MixBuffer.GetPtr();

	// Render music
	if (m_pMusicCallback)
	{
		// Sample Rate -> BPM conversion
		m_MusicCounter += nFrames * m_pMusicCallback->GetTempo() << 1;

		if (m_MusicCounter >= m_SampleRate * 5)
		{
			m_MusicCounter -= m_SampleRate * 5;
			m_pMusicCallback->RenderTick();
		}
	}

	// Make silence
	FMemory::Zero(pMixBuffer, sizeof(*pMixBuffer) * nSamples);

	// Mix master voice
	m_MasterSubmixVoice.Mix(pMixBuffer, nFrames, m_nChannels);

	return pMixBuffer;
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
