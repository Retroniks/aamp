// ----------------------------------------------------------------
// File: mod_audioplayer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <audio/mixer/mixer.h>
#include "mod_audioplayer.h"

// ----------------------------------------------------------------
// Function:	FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioPlayer::FModuleAudioPlayer(FAudioDriver* pAudioDrv) : m_pAudioDrv(pAudioDrv)
{
}

// ----------------------------------------------------------------
// Function:	~FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioPlayer::~FModuleAudioPlayer()
{
	Stop();
}

// ----------------------------------------------------------------
// Function:	Play
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Play(const FMODSong* pModule, int Flags)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	Stop();

	m_pVoicePool = m_pAudioDrv->CreateVoicePool(pModule->GetNumTracks());
	m_Player.PlaybackStart(pModule, Flags);
	m_pAudioDrv->SetMusic(this);
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Stop()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	m_pAudioDrv->DestroyVoicePool(m_pVoicePool);
	m_pAudioDrv->SetMusic(nullptr);
}

// ----------------------------------------------------------------
// Function:	IsPlaying
// Description: N/A
// ----------------------------------------------------------------
bool FModuleAudioPlayer::IsPlaying() const
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);
	return m_Player.IsPlaying();
}

// ----------------------------------------------------------------
// Function:	GetVoice
// Description: N/A
// ----------------------------------------------------------------
const FVoice* FModuleAudioPlayer::GetVoice(int i) const
{
	return m_pVoicePool->GetVoice(i);
}

// ----------------------------------------------------------------
// Function:	GetFlow
// Description: N/A
// ----------------------------------------------------------------
const FMODFlow* FModuleAudioPlayer::GetFlow() const
{
	return m_Player.GetFlow();
}

// ----------------------------------------------------------------
// Function:	GetBPM
// Description: N/A
// ----------------------------------------------------------------
int FModuleAudioPlayer::GetBPM() const
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);
	return m_Player.GetBPM();
}

// ----------------------------------------------------------------
// Function:	Tick
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Tick()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	const FMODSong* pModule = m_Player.GetModule();

	// Play tick
	m_Player.Tick();

	// Update voices
	const auto& Events = m_Player.GetFlow()->GetEvents();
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
			const FMODSong::LSample& Sample = pModule->GetInstrumentRef(Event.m_Parameter0).GetSampleRef(Event.m_Parameter1);
			pVoice->SetData(Sample.m_pData, nullptr, Sample.m_nSamples);
			pVoice->SetPlayMode((FVoice::EPlayMode)Sample.m_PlayMode);
			pVoice->SetLoopParams(Sample.m_LoopStart, Sample.m_LoopEnd);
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
}
