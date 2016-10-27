// ----------------------------------------------------------------
// File: mod_audioplayer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <audio/audiodrv.h>
#include <audio/mixer/mixer.h>
#include <audio/mixer/voice.h>
#include <audio/mixer/submixvoice.h>
#include "mod_audioplayer.h"

// ----------------------------------------------------------------
// Function:	FModuleAudioPlayer
// Description: N/A
// ----------------------------------------------------------------
FModuleAudioPlayer::FModuleAudioPlayer()
	: m_pSend(nullptr)
	, m_SampleCounter(0)
	, m_bPlaying(false)
	, m_bMono(false)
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
bool FModuleAudioPlayer::Play(const FModuleSong* pModule, FSubmixVoice& rSend)
{
	Stop();

	if (!m_Replayer.Load(pModule))
		return false;

	m_pSend = &rSend;
	m_SampleCounter = 0;

	// Initialize channel info
	m_ChannelInfos.SetNum(pModule->GetNumChannels());
	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
		m_ChannelInfos[i].m_iVoice = 2 * i;

	// Create voice group
	m_VoiceGroup.Create("Module Player", rSend, pModule->GetNumChannels() * 2);

	// Render first frame
	RenderFrame();

	// Enable background callback
	if (m_pSend)
	{
		m_bPlaying = true;
		m_pSend->SetEnabled(true);
		m_pSend->SetCallback(this);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Stop()
{
	if (m_pSend)
	{
		m_pSend->SetCallback(nullptr);
		m_pSend = nullptr;
	}

	m_Frame = FModuleFrame();
	m_ChannelInfos.Clear();
	m_VoiceGroup.Destroy();
	m_bPlaying = false;
}

// ----------------------------------------------------------------
// Function:	TogglePause
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::TogglePause()
{
	if (m_bPlaying)
		m_pSend->SetEnabled(!m_pSend->IsEnabled());
}

// ----------------------------------------------------------------
// Function:	MixCallback
// Description: N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::MixCallback(int nFrames, int SampleRate)
{
	// Mixing rate to BPM conversion
	const int SampleCounterTarget = SampleRate * 5;
	m_SampleCounter += nFrames * m_Replayer.GetTempo() << 1;
	if (m_SampleCounter < SampleCounterTarget)
		return;
	m_SampleCounter -= SampleCounterTarget;

	// Render next frame
	RenderFrame();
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

			// Toggle voice index
			rChannelInfo.m_iVoice ^= 1;

			// Get new voice
			FVoice* pNewVoice = &m_VoiceGroup.GetVoice(rChannelInfo.m_iVoice);

			// Stop previous voice
			if (rChannelInfo.m_pVoice)
			{
				pNewVoice->CopyEnvelope(*rChannelInfo.m_pVoice);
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
			rChannelInfo.m_Volume = Event.m_Parameter0; // 0 - 4096
			rChannelInfo.m_VoiceVolumeL = (rChannelInfo.m_Volume * (64 - rChannelInfo.m_Panning) >> 6) * (1.0f / 8192.0f);
			rChannelInfo.m_VoiceVolumeR = (rChannelInfo.m_Volume * (64 + rChannelInfo.m_Panning) >> 6) * (1.0f / 8192.0f);
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_VoiceVolumeL, rChannelInfo.m_VoiceVolumeR);
			break;
		}
		case FModuleEvent::PANNING:
		{
			rChannelInfo.m_Panning = m_bMono ? 0 : (Event.m_Parameter0 * 128 / 255 - 64); // Convert 0 - 255 to -64 - 64
			rChannelInfo.m_VoiceVolumeL = (rChannelInfo.m_Volume * (64 - rChannelInfo.m_Panning) >> 6) * (1.0f / 8192.0f);
			rChannelInfo.m_VoiceVolumeR = (rChannelInfo.m_Volume * (64 + rChannelInfo.m_Panning) >> 6) * (1.0f / 8192.0f);
			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_VoiceVolumeL, rChannelInfo.m_VoiceVolumeR);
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
