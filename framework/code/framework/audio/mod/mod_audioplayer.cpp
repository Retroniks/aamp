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

F_ASSERT_STATIC(std::is_trivially_destructible_v<FModuleVisFrame>);

// ----------------------------------------------------------------
// Function:	FModuleAudioPlayer
// Description:	N/A
// ----------------------------------------------------------------
FModuleAudioPlayer::FModuleAudioPlayer(FSubmixVoice& rSubmix) : m_pSubmix(&rSubmix)
{
	FMemory::Zero(m_CurrentVisFrame);
}

// ----------------------------------------------------------------
// Function:	~FModuleAudioPlayer
// Description:	N/A
// ----------------------------------------------------------------
FModuleAudioPlayer::~FModuleAudioPlayer()
{
	Stop();
}

// ----------------------------------------------------------------
// Function:	Play
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleAudioPlayer::Play(const FModuleSong* pModule)
{
	Stop();
	ClearVisualizationData();

	if (!m_Replayer.Load(pModule))
		return false;

	// Initialize channel info
	m_ChannelInfos.SetNum(pModule->GetNumChannels());
	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
		m_ChannelInfos[i].m_iVoice = 2 * i;

	// Create voice group
	m_VoiceGroup = m_pSubmix->CreateVoices<FModuleVoice>(pModule->GetNumChannels() * 2);
	m_VoiceGroup->SetVolumeDB(m_VolumeDB);

	// Reset states
	m_Frame.m_State = m_Replayer.GetState();
	m_CurrentVisFrame.m_State = m_Frame.m_State;
	m_bPlaying = true;

	// Enable background callback
	m_pSubmix->SetMusicCallback(this);
	m_pSubmix->SetEnabled(true);

	return true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Stop()
{
	m_pSubmix->SetMusicCallback(nullptr);

	m_bPlaying = false;
	m_ChannelInfos.Clear();
	m_VoiceGroup.Reset();
	m_Frame = {};

	F_CRITICAL_SECTION_SCOPE(m_MutexVisFrames);
	FMemory::Zero(m_CurrentVisFrame);
}

// ----------------------------------------------------------------
// Function:	DumbSeek
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::DumbSeek(float32 TargetPosition)
{
	if (m_bPlaying)
	{
		// Disable submix to not block audio thread
		m_pSubmix->SetEnabled(false);

		F_CRITICAL_SECTION_SCOPE(m_Mutex);

		const FModuleLoopMode LoopMode = m_Replayer.GetLoopMode();
		const FModuleSong* pSong = m_Replayer.GetSong();
		const float32 SmallNumber = 0.001f;
		bool bFirstIteration = true;

		// Disable looping
		m_Replayer.SetLoopMode(FModuleLoopMode::NEVER);

		while (m_bPlaying)
		{
			const FModuleState& State = m_Frame.m_State;
			const float32 Position = State.GetNormalizedPosition();

			if (bFirstIteration)
			{
				if (FMath::IsAlmostEqual(Position, TargetPosition, SmallNumber))
					break;
				else if (Position > TargetPosition)
					m_Replayer.Load(pSong);

				bFirstIteration = false;
			}
			else if (Position >= TargetPosition - SmallNumber)
			{
				break;
			}

			RenderFrame(0, true);
		}

		if (m_VoiceGroup != nullptr)
		{
			for (int i = m_VoiceGroup->GetNumVoices(); i--;)
				m_VoiceGroup->GetVoice(i).Stop();
		}

		// Restore looping and and start callback
		m_Replayer.SetLoopMode(LoopMode);
		m_pSubmix->SetEnabled(true);
	}
}

// ----------------------------------------------------------------
// Function:	UpdateVisualization
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleAudioPlayer::UpdateVisualization(uint64 SampleClock, FModuleVisFrame& rFrame)
{
	F_CRITICAL_SECTION_SCOPE(m_MutexVisFrames);

	FModuleVisFrame* pNextFrame;

	// Consume frames from ring buffer
	while ((pNextFrame = m_VisFrames.Peek()) && pNextFrame->m_SampleClock <= SampleClock)
	{
		m_VisFrames.Pop(m_CurrentVisFrame);
	}

	rFrame = m_CurrentVisFrame;
	return m_CurrentVisFrame.m_bValid;
}

// ----------------------------------------------------------------
// Function:	SetVolumeDB
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetVolumeDB(float dB)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_VolumeDB = dB;

	if (m_VoiceGroup)
		m_VoiceGroup->SetVolumeDB(dB);
}

// ----------------------------------------------------------------
// Function:	SetMono
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetMono(bool bMono)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_bMono = bMono;
}

// ----------------------------------------------------------------
// Function:	SetVisualize
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetVisualize(bool bVisualize)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_MutexVisFrames.Lock();

	if (bVisualize)
		m_VisFrames.Alloc(64);
	else
		m_VisFrames.Free();

	m_MutexVisFrames.Unlock();
	m_bVisualize = bVisualize;
}

// ----------------------------------------------------------------
// Function:	SetLoopMode
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetLoopMode(FModuleLoopMode LoopMode)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_Replayer.SetLoopMode(LoopMode);
}

// ----------------------------------------------------------------
// Function:	SetChannelMute
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetChannelMute(int iChannel, bool bMute)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (m_ChannelInfos.IsValidIndex(iChannel))
		m_ChannelInfos[iChannel].m_bMute = bMute;
}

// ----------------------------------------------------------------
// Function:	SetInterpolation
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::SetInterpolation(bool bInterpolation)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	if (m_VoiceGroup == nullptr)
		return;

	for (int i = 0; i < m_VoiceGroup->GetNumVoices(); i++)
		m_VoiceGroup->GetVoice(i).SetInterpolation(bInterpolation);
}

// ----------------------------------------------------------------
// Function:	GetNumChannels
// Description:	N/A
// ----------------------------------------------------------------
int FModuleAudioPlayer::GetNumChannels() const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	return m_ChannelInfos.GetNum();
}

// ----------------------------------------------------------------
// Function:	RenderFrame
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::RenderFrame(uint64 SampleClock, bool bSeek)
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
			pNewVoice->SetVolume(rChannelInfo.m_aVoiceVolume[0], rChannelInfo.m_aVoiceVolume[1]);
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
			rChannelInfo.m_aVolume[0] = Event.m_Parameter0; // 0 - 8192
			rChannelInfo.m_aVolume[1] = Event.m_Parameter1; // 0 - 8192

			if (m_bMono)
			{
				rChannelInfo.m_aVoiceVolume[0] =
				rChannelInfo.m_aVoiceVolume[1] = (rChannelInfo.m_aVolume[0] + rChannelInfo.m_aVolume[1]) * (0.5f / 8192.0f);
			}
			else
			{
				rChannelInfo.m_aVoiceVolume[0] = rChannelInfo.m_aVolume[0] * (1.0f / 8192.0f);
				rChannelInfo.m_aVoiceVolume[1] = rChannelInfo.m_aVolume[1] * (1.0f / 8192.0f);
			}

			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetVolume(rChannelInfo.m_aVoiceVolume[0], rChannelInfo.m_aVoiceVolume[1]);
			break;
		}
		default:
			F_BREAKPOINT;
		}
	}

	if (!bSeek)
	{
		// Update channels
		for (LChannelInfo& rChannelInfo : m_ChannelInfos)
		{
			++rChannelInfo.m_NoteAge;

			if (rChannelInfo.m_pVoice)
				rChannelInfo.m_pVoice->SetMute(rChannelInfo.m_bMute);
		}

		// Visualize
		if (m_bVisualize)
			ProduceVisualizationData(SampleClock);
	}

	// Stop playback if reached end
	if (bEndOfSong)
		Stop();
	else
		FMusicCallback::SetTempo(m_Frame.m_State.GetTempo());
}

// ----------------------------------------------------------------
// Function:	ClearVisualizationData
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::ClearVisualizationData()
{
	F_ASSERT(!m_bPlaying);
	F_CRITICAL_SECTION_SCOPE(m_MutexVisFrames);

	m_VisFrames.Clear();
	FMemory::Zero(m_CurrentVisFrame);
}

// ----------------------------------------------------------------
// Function:	ProduceVisualizationData
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::ProduceVisualizationData(uint64 SampleClock)
{
	FModuleVisFrame Vis;
	Vis.m_bValid = true;
	Vis.m_State = m_Frame.m_State;
	Vis.m_SampleClock = SampleClock;

	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
	{
		const LChannelInfo& ChannelInfo = m_ChannelInfos[i];
		auto& rVisChannel = Vis.m_aChannels[i];

		if (ChannelInfo.m_pVoice == nullptr)
		{
			FMemory::Zero(rVisChannel);
			continue;
		}

		rVisChannel.m_NoteAge = ChannelInfo.m_NoteAge;
		rVisChannel.m_bMuted = ChannelInfo.m_bMute;
		rVisChannel.m_bPlaying = ChannelInfo.m_pVoice->IsPlaying();

		if (ChannelInfo.m_bMute)
		{
			rVisChannel.m_aOutput[0] = 0.0f;
			rVisChannel.m_aOutput[1] = 0.0f;
		}
		else
		{
			const float32 RMS = ChannelInfo.m_pVoice->GetRMS();
			rVisChannel.m_aOutput[0] = RMS * ChannelInfo.m_aVoiceVolume[0];
			rVisChannel.m_aOutput[1] = RMS * ChannelInfo.m_aVoiceVolume[1];
		}
	}

	m_MutexVisFrames.Lock();

	if (m_VisFrames.GetNumFree() > 0)
		m_VisFrames.Push(Vis);
#ifndef F_RELEASE
	else
		FLog::Warning("[FModuleAudioPlayer] Visualization buffer is full");
#endif

	m_MutexVisFrames.Unlock();
}
