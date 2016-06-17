// ----------------------------------------------------------------
// File: mod_audioplayer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <audio/mixer/mixer.h>
#include "mod_audioplayer.h"

// ----------------------------------------------------------------
// Function:	FModuleAudioReplayer
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioReplayer::FModuleAudioReplayer(FAudioDriver* pAudioDrv) : m_pAudioDrv(pAudioDrv), m_bPlaying(false)
{
}

// ----------------------------------------------------------------
// Function:	~FModuleAudioReplayer
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioReplayer::~FModuleAudioReplayer()
{
	Stop();
}

// ----------------------------------------------------------------
// Function:	Play
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioReplayer::Play(const FModuleSong* pModule, int Flags)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	Stop();

	m_pVoicePool = m_pAudioDrv->CreateVoicePool(pModule->GetNumChannels());
	m_Replayer.Load(pModule, Flags);
	m_pAudioDrv->SetMusic(this);
	m_bPlaying = true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioReplayer::Stop()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	m_pAudioDrv->DestroyVoicePool(m_pVoicePool);
	m_pAudioDrv->SetMusic(nullptr);
	m_bPlaying = false;
}

// ----------------------------------------------------------------
// Function:	GetVoice
// Description: N/A
// ----------------------------------------------------------------
const FVoice* FModuleAudioReplayer::GetVoice(int i) const
{
	return m_pVoicePool->GetVoice(i);
}

// ----------------------------------------------------------------
// Function:	GetFlow
// Description: N/A
// ----------------------------------------------------------------
const FMODFlow* FModuleAudioReplayer::GetFlow() const
{
	return m_Replayer.GetFlow();
}

// ----------------------------------------------------------------
// Function:	GetBPM
// Description: N/A
// ----------------------------------------------------------------
int FModuleAudioReplayer::GetBPM() const
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);
	return m_Replayer.GetFlow()->GetBPM();
}

// ----------------------------------------------------------------
// Function:	Tick
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioReplayer::Tick()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	const FModuleSong* pModule = m_Replayer.GetSong();

	// Play tick
	m_Replayer.RenderTick();

	// Update voices
	const auto& Events = m_Replayer.GetFlow()->GetEvents();
	for (const FModuleEvent& Event : Events)
	{
		FVoice* pVoice = m_pVoicePool->GetVoice(Event.m_iChannel);

		switch (Event.m_Type)
		{
		case FModuleEvent::START:
		{
			pVoice->SetPosition(Event.m_Parameter0);
			pVoice->Enable();
			break;
		}
		case FModuleEvent::STOP:
		{
			pVoice->Disable();
			break;
		}
		case FModuleEvent::RATE:
		{
			pVoice->SetSampleRate(Event.m_Parameter0);
			break;
		}
		case FModuleEvent::SAMPLE:
		{
			const FModuleSample* pSample = pModule->GetInstrumentRef(Event.m_Parameter0).GetSample(Event.m_Parameter1);
			pVoice->SetData(pSample->m_pData, nullptr, pSample->m_nSamples);
			pVoice->SetPlayMode((FVoice::EPlayMode)pSample->m_PlayMode);
			pVoice->SetLoopParams(pSample->m_LoopStart, pSample->m_LoopEnd);
			break;
		}
		case FModuleEvent::VOLUME:
		{
			pVoice->SetVolume(Event.m_Parameter0);
			break;
		}
		case FModuleEvent::PANNING:
		{
			pVoice->SetPan(Event.m_Parameter0 * 128 / 255 - 64); // Convert 0 - 255 to -64 - 64
			break;
		}
		default:
			F_BREAKPOINT;
		}
	}

	// Stop playback if reached end
	if (m_Replayer.IsEndOfSong())
		Stop();
}
