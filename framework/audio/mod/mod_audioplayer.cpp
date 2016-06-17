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
FModuleAudioReplayer::FModuleAudioReplayer(FAudioDriver* pAudioDrv) : m_pAudioDrv(pAudioDrv)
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
void FModuleAudioReplayer::Play(const FModule* pModule, int Flags)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	Stop();

	m_pVoicePool = m_pAudioDrv->CreateVoicePool(pModule->GetNumTracks());
	m_Replayer.PlaybackStart(pModule, Flags);
	m_pAudioDrv->SetMusic(this);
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
}

// ----------------------------------------------------------------
// Function:	IsPlaying
// Description: N/A
// ----------------------------------------------------------------
bool FModuleAudioReplayer::IsPlaying() const
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);
	return m_Replayer.IsPlaying();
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
	return m_Replayer.GetBPM();
}

// ----------------------------------------------------------------
// Function:	Tick
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioReplayer::Tick()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	const FModule* pModule = m_Replayer.GetModule();

	// Play tick
	m_Replayer.Tick();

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
			const FModuleSample& Sample = pModule->GetInstrumentRef(Event.m_Parameter0).GetSampleRef(Event.m_Parameter1);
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
