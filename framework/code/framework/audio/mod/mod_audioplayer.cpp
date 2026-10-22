// ----------------------------------------------------------------
// File: mod_audioplayer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <audio/base/audiodrv.h>
#include <audio/base/audioutil.h>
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

	Start(pModule);

	return true;
}

// ----------------------------------------------------------------
// Function:	PlaySection
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleAudioPlayer::PlaySection(const FModuleSong* pModule, const FModuleSections& Sections, int iSection)
{
	Stop();
	ClearVisualizationData();

	if (!m_Replayer.Load(pModule) || !m_Replayer.StartSection(Sections, iSection, true))
		return false;

	Start(pModule);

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
	m_VirtualChannelInfos.Clear();
	m_VoiceGroup.Reset();
	m_AdlibVoiceGroup.Reset();
	m_Frame = {};

	F_CRITICAL_SECTION_SCOPE(m_MutexVisFrames);
	FMemory::Zero(m_CurrentVisFrame);
}

// ----------------------------------------------------------------
// Function:	Seek
// Description:	Plays the section from its start without mixing unless the time is ahead in the playing section
// ----------------------------------------------------------------
void FModuleAudioPlayer::Seek(const FModuleSections& Sections, int iSection, FDuration Time)
{
	if (m_bPlaying)
	{
		// Disable submix to not block audio thread
		m_pSubmix->SetEnabled(false);

		m_Mutex.Lock();

		if (m_AdlibVoiceGroup != nullptr)
			m_AdlibVoiceGroup->GetVoice(0).SetSeek(true);

		// The song can leave its section in AUTO or ALWAYS loop mode, so the playing order tells which section plays
		FDuration SectionTime;
		if (Sections.FindPlaying(m_Frame.m_State, SectionTime) != iSection || SectionTime > Time)
		{
			if (m_Replayer.StartSection(Sections, iSection, m_Replayer.GetState().IsPlayingSingleSection()))
			{
				ResetVirtualChannels();
				m_Frame.m_State = m_Replayer.GetState();
			}
			else
			{
				Stop();
			}
		}

		while (m_bPlaying && Sections.FindPlaying(m_Frame.m_State, SectionTime) == iSection && SectionTime < Time)
			RenderFrame(0, true);

		// Recreate voices
		if (m_bPlaying)
			ResetVoices();

		if (m_AdlibVoiceGroup != nullptr)
			m_AdlibVoiceGroup->GetVoice(0).SetSeek(false);

		// Discard visualization frames from before the seek
		m_MutexVisFrames.Lock();
		m_VisFrames.Clear();
		m_CurrentVisFrame.m_State = m_Frame.m_State;
		m_MutexVisFrames.Unlock();

		// Enable submix
		m_Mutex.Unlock();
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

	if (m_VoiceGroup != nullptr)
		m_VoiceGroup->SetVolumeDB(dB + m_SongVolumeDB);

	if (m_AdlibVoiceGroup != nullptr)
		m_AdlibVoiceGroup->SetVolumeDB(dB + m_AdlibVolumeDB);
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

	m_bInterpolation = bInterpolation;

	if (m_VoiceGroup != nullptr)
	{
		for (int i = 0; i < m_VoiceGroup->GetNumVoices(); i++)
			m_VoiceGroup->GetVoice(i).SetInterpolation(bInterpolation);
	}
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
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::Start(const FModuleSong* pModule)
{
	// Initialize channel info
	m_ChannelInfos.SetNum(pModule->GetNumChannels());

	// Set mix volume which is stored as 0 - 128 in the module
	m_SongVolumeDB = FAudioUtil::ConvertLinear2dB(float32(pModule->GetMixVolume()) / 128.0f);

	ResetVirtualChannels();
	ResetVoices();

	// Create one voice for all AdLib channels
	for (int i = 0; i < pModule->GetNumChannels(); i++)
	{
		if (pModule->GetAdlibChannel(i) != -1)
		{
			m_AdlibVolumeDB = FAudioUtil::ConvertLinear2dB(pModule->GetAdlibGain());
			m_AdlibVoiceGroup = m_pSubmix->CreateVoices<FModuleAdlibVoice>(1);
			m_AdlibVoiceGroup->SetVolumeDB(m_VolumeDB + m_AdlibVolumeDB);
			break;
		}
	}

	// Reset states
	m_Frame.m_State = m_Replayer.GetState();
	m_CurrentVisFrame.m_State = m_Frame.m_State;
	m_bPlaying = true;

	// Enable background callback
	m_pSubmix->SetMusicCallback(this);
	m_pSubmix->SetEnabled(true);
}

// ----------------------------------------------------------------
// Function:	ResetVirtualChannels
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::ResetVirtualChannels()
{
	const int nVirtualChannels = m_Replayer.GetNumVirtualChannels();

	m_VirtualChannelInfos.Clear();
	m_VirtualChannelInfos.SetNum(nVirtualChannels);

	for (int i = 0; i < nVirtualChannels; i++)
		m_VirtualChannelInfos[i].m_iVoice = 2 * i;
}

// ----------------------------------------------------------------
// Function:	ResetVoices
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::ResetVoices()
{
	for (LVirtualChannelInfo& rVirtualChannelInfo : m_VirtualChannelInfos)
		rVirtualChannelInfo.m_pVoice = nullptr;

	m_VoiceGroup = m_pSubmix->CreateVoices<FModuleVoice>(m_VirtualChannelInfos.GetNum() * 2);
	m_VoiceGroup->SetVolumeDB(m_VolumeDB + m_SongVolumeDB);

	for (int i = 0; i < m_VoiceGroup->GetNumVoices(); i++)
		m_VoiceGroup->GetVoice(i).SetInterpolation(m_bInterpolation);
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
	const FModuleSong* pSong = m_Replayer.GetSong();
	for (const FModuleEvent& Event : m_Frame.m_Events)
	{
		const int iAdlibChannel = pSong->GetAdlibChannel(Event.m_iChannel);
		if (iAdlibChannel != -1)
		{
			RenderAdlibEvent(iAdlibChannel, Event);
			continue;
		}

		LVirtualChannelInfo& rVirtualChannelInfo = m_VirtualChannelInfos[Event.m_iVirtualChannel];
		rVirtualChannelInfo.m_iChannel = Event.m_iChannel;

		switch (Event.m_Type)
		{
		case FModuleEvent::SAMPLE:
		{
			rVirtualChannelInfo.m_iInstrument = Event.m_Parameter0;
			rVirtualChannelInfo.m_iSample = Event.m_Parameter1;
			break;
		}
		case FModuleEvent::START:
		{
			const FModuleSample& Sample = pSong->GetInstrument(rVirtualChannelInfo.m_iInstrument).GetSample(rVirtualChannelInfo.m_iSample);

			// Reset age
			rVirtualChannelInfo.m_NoteAge = -1;

			// Toggle voice index
			rVirtualChannelInfo.m_iVoice ^= 1;

			// Get new voice
			FModuleVoice* pNewVoice = &m_VoiceGroup->GetVoice(rVirtualChannelInfo.m_iVoice);

			// Stop previous voice
			if (rVirtualChannelInfo.m_pVoice)
			{
				pNewVoice->CopyRMS(*rVirtualChannelInfo.m_pVoice);
				rVirtualChannelInfo.m_pVoice->Stop();
			}

			// Set parameters and start voice
			pNewVoice->SetVolume(rVirtualChannelInfo.m_aVoiceVolume[0], rVirtualChannelInfo.m_aVoiceVolume[1]);
			pNewVoice->SetDownmix(m_bMono);
			pNewVoice->SetWaveform(&Sample.m_Waveform);
			pNewVoice->SetSampleRate(rVirtualChannelInfo.m_SampleRate);
			pNewVoice->SetResonantFilter(rVirtualChannelInfo.m_FilterCutoff, rVirtualChannelInfo.m_FilterResonance);
			pNewVoice->Start(Event.m_Parameter0);

			rVirtualChannelInfo.m_pVoice = pNewVoice;
			break;
		}
		case FModuleEvent::STOP:
		{
			if (rVirtualChannelInfo.m_pVoice)
				rVirtualChannelInfo.m_pVoice->Stop();
			break;
		}
		case FModuleEvent::RESUME:
		{
			if (rVirtualChannelInfo.m_pVoice)
				rVirtualChannelInfo.m_pVoice->Resume();
			break;
		}
		case FModuleEvent::RELEASE_SUSTAIN_LOOP:
		{
			if (rVirtualChannelInfo.m_pVoice)
				rVirtualChannelInfo.m_pVoice->ReleaseSustainLoop();
			break;
		}
		case FModuleEvent::RATE:
		{
			rVirtualChannelInfo.m_SampleRate = Event.m_Parameter0;
			if (rVirtualChannelInfo.m_pVoice)
				rVirtualChannelInfo.m_pVoice->SetSampleRate(rVirtualChannelInfo.m_SampleRate);
			break;
		}
		case FModuleEvent::VOLUME:
		{
			rVirtualChannelInfo.m_aVolume[0] = Event.m_Parameter0; // 0 - 8192
			rVirtualChannelInfo.m_aVolume[1] = Event.m_Parameter1; // 0 - 8192

			if (m_bMono)
			{
				rVirtualChannelInfo.m_aVoiceVolume[0] =
				rVirtualChannelInfo.m_aVoiceVolume[1] = (rVirtualChannelInfo.m_aVolume[0] + rVirtualChannelInfo.m_aVolume[1]) * (0.5f / 8192.0f);
			}
			else
			{
				rVirtualChannelInfo.m_aVoiceVolume[0] = rVirtualChannelInfo.m_aVolume[0] * (1.0f / 8192.0f);
				rVirtualChannelInfo.m_aVoiceVolume[1] = rVirtualChannelInfo.m_aVolume[1] * (1.0f / 8192.0f);
			}

			if (rVirtualChannelInfo.m_pVoice != nullptr)
			{
				rVirtualChannelInfo.m_pVoice->SetVolume(rVirtualChannelInfo.m_aVoiceVolume[0], rVirtualChannelInfo.m_aVoiceVolume[1]);
				rVirtualChannelInfo.m_pVoice->SetDownmix(m_bMono);
			}
			break;
		}
		case FModuleEvent::RESONANT_FILTER:
		{
			rVirtualChannelInfo.m_FilterCutoff = Event.m_Parameter0;
			rVirtualChannelInfo.m_FilterResonance = Event.m_Parameter1;

			if (rVirtualChannelInfo.m_pVoice)
				rVirtualChannelInfo.m_pVoice->SetResonantFilter(rVirtualChannelInfo.m_FilterCutoff, rVirtualChannelInfo.m_FilterResonance);
			break;
		}
		default:
			F_BREAKPOINT;
		}
	}

	if (!bSeek)
	{
		// Update virtual channels
		for (LVirtualChannelInfo& rVirtualChannelInfo : m_VirtualChannelInfos)
		{
			++rVirtualChannelInfo.m_NoteAge;

			if (rVirtualChannelInfo.m_pVoice)
				rVirtualChannelInfo.m_pVoice->SetMute(m_ChannelInfos[rVirtualChannelInfo.m_iChannel].m_bMute);
		}

		if (m_AdlibVoiceGroup != nullptr)
		{
			for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
			{
				const int iAdlibChannel = pSong->GetAdlibChannel(i);
				if (iAdlibChannel != -1)
					m_AdlibVoiceGroup->GetVoice(0).SetMute(iAdlibChannel, m_ChannelInfos[i].m_bMute);
			}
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
// Function:	RenderAdlibEvent
// Description:	N/A
// ----------------------------------------------------------------
void FModuleAudioPlayer::RenderAdlibEvent(int iAdlibChannel, const FModuleEvent& Event)
{
	FModuleAdlibVoice& rVoice = m_AdlibVoiceGroup->GetVoice(0);

	switch (Event.m_Type)
	{
	case FModuleEvent::SAMPLE:
		rVoice.SetInstrument(iAdlibChannel, &m_Replayer.GetSong()->GetInstrument(Event.m_Parameter0).m_Adlib);
		break;
	case FModuleEvent::START:
		rVoice.KeyOn(iAdlibChannel, true);
		break;
	case FModuleEvent::STOP:
		rVoice.KeyOff(iAdlibChannel);
		break;
	case FModuleEvent::RESUME:
		rVoice.KeyOn(iAdlibChannel, false);
		break;
	case FModuleEvent::RATE:
		rVoice.SetFrequency(iAdlibChannel, Event.m_Parameter0);
		break;
	case FModuleEvent::VOLUME:
		rVoice.SetVolume(iAdlibChannel, Event.m_Parameter0 >> 7);
		break;
	default:
		break;
	}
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

	bool abHasVoice[F_MOD_MAX_CHANNELS] = { };

	// A channel without a voice still shows its mute
	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
	{
		FMemory::Zero(Vis.m_aChannels[i]);
		Vis.m_aChannels[i].m_bMuted = m_ChannelInfos[i].m_bMute;
	}

	// A channel shows all virtual channels it owns, which is only one unless the tracker allocates voices dynamically
	for (const LVirtualChannelInfo& VirtualChannelInfo : m_VirtualChannelInfos)
	{
		if (VirtualChannelInfo.m_pVoice == nullptr)
			continue;

		const int iChannel = VirtualChannelInfo.m_iChannel;
		const bool bMute = m_ChannelInfos[iChannel].m_bMute;
		auto& rVisChannel = Vis.m_aChannels[iChannel];

		// Show the age of the youngest note
		if (!abHasVoice[iChannel] || VirtualChannelInfo.m_NoteAge < rVisChannel.m_NoteAge)
			rVisChannel.m_NoteAge = VirtualChannelInfo.m_NoteAge;

		abHasVoice[iChannel] = true;
		rVisChannel.m_bPlaying = rVisChannel.m_bPlaying || VirtualChannelInfo.m_pVoice->IsPlaying();

		// The voices of a channel are uncorrelated, so their levels add as powers
		if (!bMute)
		{
			const float32 RMS = VirtualChannelInfo.m_pVoice->GetRMS();
			const float32 OutputL = RMS * VirtualChannelInfo.m_aVoiceVolume[0];
			const float32 OutputR = RMS * VirtualChannelInfo.m_aVoiceVolume[1];
			rVisChannel.m_aOutput[0] += OutputL * OutputL;
			rVisChannel.m_aOutput[1] += OutputR * OutputR;
		}
	}

	for (int i = 0; i < m_ChannelInfos.GetNum(); i++)
	{
		Vis.m_aChannels[i].m_aOutput[0] = FMath::Sqrt(Vis.m_aChannels[i].m_aOutput[0]);
		Vis.m_aChannels[i].m_aOutput[1] = FMath::Sqrt(Vis.m_aChannels[i].m_aOutput[1]);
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
