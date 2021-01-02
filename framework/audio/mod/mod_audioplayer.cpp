// ----------------------------------------------------------------
// File: mod_audioplayer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <audio/base/audiodrv.h>
#include <audio/base/mixer/mixer.h>
#include <audio/base/mixer/submixvoice.h>
#include "mod_audioplayer.h"
#include "mod_voice.h"

// ----------------------------------------------------------------
// Function:	FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioPlayer::FModuleAudioPlayer(FSubmixVoice& rSubmix) : m_pSubmix(&rSubmix)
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
bool FModuleAudioPlayer::Play(const FModuleSong* pModule)
{
	Stop();

	if (!m_Replayer.Load(pModule))
		return false;

	m_bPlaying = true;
	m_bPlayedFirstFrame = false;

	// Initialize channel info
	m_ChannelInfos.SetNum(pModule->GetNumChannels());
	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
		m_ChannelInfos[i].m_iVoice = 2 * i;

	// Create voice group
	m_VoiceGroup = m_pSubmix->CreateVoices<FModuleVoice>(pModule->GetNumChannels() * 2);
	m_VoiceGroup->SetVolumeDB(m_VolumeDB);

	// Enable background callback
	m_pSubmix->SetMusicCallback(this);
	m_pSubmix->SetEnabled(true);

	return true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Stop()
{
	m_pSubmix->SetMusicCallback(nullptr);

	m_Frame = FModuleFrame();
	m_ChannelInfos.Clear();
	m_VoiceGroup.Reset();
	m_bPlaying = false;
	m_bPlayedFirstFrame = false;
}

// ----------------------------------------------------------------
// Function:	TogglePause
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::TogglePause()
{
	if (m_bPlaying)
		m_pSubmix->SetEnabled(!m_pSubmix->IsEnabled());
}

// ----------------------------------------------------------------
// Function:	SetVolumeDB
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetVolumeDB(float dB)
{
	m_VolumeDB = dB;

	if (m_VoiceGroup)
		m_VoiceGroup->SetVolumeDB(dB);
}

// ----------------------------------------------------------------
// Function:	SetInterpolation
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetInterpolation(FModuleVoice::FInterpolation Interpolation)
{
	if (m_VoiceGroup)
	{
		for (int i = 0; i < m_VoiceGroup->GetNumVoices(); i++)
			m_VoiceGroup->GetVoice(i).SetInterpolation(Interpolation);
	}
}

// ----------------------------------------------------------------
// Function:	RenderFrame
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::RenderFrame()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	// Render module tick
	const bool bEndOfSong = !m_Replayer.RenderFrame(m_Frame);

	// Update voices
	for (const FModuleEvent& Event : m_Frame.m_Events)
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
			const FModuleSong* pModule = m_Replayer.GetSong();
			const FModuleSample& Sample = pModule->GetInstrument(rChannelInfo.m_iInstrument).GetSample(rChannelInfo.m_iSample);

			// Reset age
			rChannelInfo.m_NoteAge = -1;

			// Toggle voice index
			rChannelInfo.m_iVoice ^= 1;

			// Get new voice
			FModuleVoice* pNewVoice = &m_VoiceGroup->GetVoice(rChannelInfo.m_iVoice);

			// Stop previous voice
			if (rChannelInfo.m_pVoice)
			{
				pNewVoice->CopyRMS(*rChannelInfo.m_pVoice);
				rChannelInfo.m_pVoice->Stop();
			}

			// Set parameters and start voice
			pNewVoice->SetVolume(rChannelInfo.m_VoiceVolumeL, rChannelInfo.m_VoiceVolumeR);
			pNewVoice->SetWaveform(&Sample.m_Waveform);
			pNewVoice->SetSampleRate(rChannelInfo.m_SampleRate);
			pNewVoice->Start(Event.m_Parameter0);

			rChannelInfo.m_pVoice = pNewVoice;
			break;
		}
		case FModuleEvent::STOP:
		{
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->Stop();
			break;
		}
		case FModuleEvent::RESUME:
		{
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->Resume();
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
			rChannelInfo.m_VolumeL = rChannelInfo.m_bMute ? 0 : Event.m_Parameter0; // 0 - 8192
			rChannelInfo.m_VolumeR = rChannelInfo.m_bMute ? 0 : Event.m_Parameter1; // 0 - 8192

			if (m_bMono)
			{
				rChannelInfo.m_VoiceVolumeL =
				rChannelInfo.m_VoiceVolumeR = (rChannelInfo.m_VolumeL + rChannelInfo.m_VolumeR) * (0.5f / 8192.0f);
			}
			else
			{
				rChannelInfo.m_VoiceVolumeL = rChannelInfo.m_VolumeL * (1.0f / 8192.0f);
				rChannelInfo.m_VoiceVolumeR = rChannelInfo.m_VolumeR * (1.0f / 8192.0f);
			}

			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_VoiceVolumeL, rChannelInfo.m_VoiceVolumeR);
			break;
		}
		default:
			F_BREAKPOINT;
		}
	}

	// Mute channels
	for (LChannelInfo& rChannelInfo : m_ChannelInfos)
	{
		++rChannelInfo.m_NoteAge;

		if (rChannelInfo.m_bMute && rChannelInfo.m_pVoice)
			rChannelInfo.m_pVoice->SetVolume(0.0f, 0.0f);
	}

	// Stop playback if reached end
	if (bEndOfSong)
		Stop();
	else
		FMusicCallback::SetTempo(m_Frame.m_FlowState.GetTempo());

	m_bPlayedFirstFrame = true;
}
