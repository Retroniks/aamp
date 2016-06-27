// ----------------------------------------------------------------
// File: mod_audioplayer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <audio/audiodrv.h>
#include <audio/mixer/mixer.h>
#include <audio/mixer/voice.h>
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
bool FModuleAudioReplayer::Play(const FModuleSong* pModule, int Flags, FSubmixVoice& rSend)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	Stop();

	if (!m_Replayer.Load(pModule, Flags)) {
		return true;
	}

	// Initialize channel info
	m_ChannelInfos.SetNum(pModule->GetNumChannels());
	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
		m_ChannelInfos[i].m_iVoice = 2 * i;

	// Create voice group
	m_VoiceGroup.Create("Module Player", m_pAudioDrv->GetMixer(), rSend, pModule->GetNumChannels() * 2);

	// Set background callback
	m_pAudioDrv->GetMixer().SetMusicCallback(this);

	m_bPlaying = true;

	return false;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioReplayer::Stop()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_pAudioDrv->GetMixer().SetMusicCallback(nullptr);
	m_ChannelInfos.Clear();
	m_VoiceGroup.Destroy();
	m_bPlaying = false;
}

// ----------------------------------------------------------------
// Function:	GetChannelInfo
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioReplayer::LChannelInfo FModuleAudioReplayer::GetChannelInfo(int i) const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	return m_ChannelInfos[i];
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
// Function:	GetTempo
// Description: N/A
// ----------------------------------------------------------------
int FModuleAudioReplayer::GetTempo() const
{
	return m_Replayer.GetFlow()->GetBPM();
}

// ----------------------------------------------------------------
// Function:	RenderTick
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioReplayer::RenderTick()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	const FModuleSong* pModule = m_Replayer.GetSong();

	// Render module tick
	const bool bEndOfSong = !m_Replayer.RenderTick();

	// Update voices
	const auto& Events = m_Replayer.GetFlow()->GetEvents();
	for (const FModuleEvent& Event : Events)
	{
		LChannelInfo& rChannelInfo = m_ChannelInfos[Event.m_iChannel];

		switch (Event.m_Type)
		{
		case FModuleEvent::SAMPLE:
		{
			rChannelInfo.m_iInstrument = Event.m_Parameter0;
			rChannelInfo.m_iSample = Event.m_Parameter1;
			break;
		}
		case FModuleEvent::START:
		{
			const FModuleSample* pSample = pModule->GetInstrumentRef(rChannelInfo.m_iInstrument).GetSample(rChannelInfo.m_iSample);

			// Stop previous voice
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->Stop();

			// Get next voice
			rChannelInfo.m_iVoice ^= 1;
			rChannelInfo.m_pVoice = &m_VoiceGroup.GetVoice(rChannelInfo.m_iVoice);
			F_ASSERT2(!rChannelInfo.m_pVoice->IsPlaying(), "Audio may click");

			// Set parameters and start voice
			rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_VolumeL, rChannelInfo.m_VolumeR);
			rChannelInfo.m_pVoice->SetWaveform(&pSample->m_Waveform);
			rChannelInfo.m_pVoice->SetSampleRate(rChannelInfo.m_SampleRate);
			rChannelInfo.m_pVoice->Start(Event.m_Parameter0);
			break;
		}
		case FModuleEvent::STOP:
		{
			if (rChannelInfo.m_pVoice)
			{
				rChannelInfo.m_pVoice->Stop();
				rChannelInfo.m_pVoice = nullptr;
			}
			break;
		}
		case FModuleEvent::RATE:
		{
			rChannelInfo.m_SampleRate = Event.m_Parameter0;
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetSampleRate(rChannelInfo.m_SampleRate);
			break;
		}
		case FModuleEvent::VOLUME:
		{
			rChannelInfo.m_Volume = Event.m_Parameter0; // 0 - 128
			rChannelInfo.m_VolumeL = (rChannelInfo.m_Volume * (64 - rChannelInfo.m_Panning) >> 6) * (1.0f / 256.0f);
			rChannelInfo.m_VolumeR = (rChannelInfo.m_Volume * (64 + rChannelInfo.m_Panning) >> 6) * (1.0f / 256.0f);
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_VolumeL, rChannelInfo.m_VolumeR);
			break;
		}
		case FModuleEvent::PANNING:
		{
			rChannelInfo.m_Panning = Event.m_Parameter0 * 128 / 255 - 64; // Convert 0 - 255 to -64 - 64
			rChannelInfo.m_VolumeL = (rChannelInfo.m_Volume * (64 - rChannelInfo.m_Panning) >> 6) * (1.0f / 256.0f);
			rChannelInfo.m_VolumeR = (rChannelInfo.m_Volume * (64 + rChannelInfo.m_Panning) >> 6) * (1.0f / 256.0f);
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_VolumeL, rChannelInfo.m_VolumeR);
			break;
		}
		default:
			F_BREAKPOINT;
		}
	}

	// Stop playback if reached end
	if (bEndOfSong)
		Stop();
}
