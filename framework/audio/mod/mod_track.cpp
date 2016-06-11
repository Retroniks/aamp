// ----------------------------------------------------------------
// File: mod_track.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_tables.h"
#include "mod_track.h"

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::Initialize(const FMODSong* pSong, FVoice* pChannel, int iChannel, int DefaultPan)
{
	m_pSong = pSong;
	m_pMixerVoice = pChannel;

	m_iChannel		= iChannel;
	m_NoteNumber	= -1;
	m_iInstrument	= -1;
	m_iSample		= -1;
	m_pInstrument	= nullptr;
	m_pSample		= nullptr;
	m_Period 		= 0;
	m_Pan			= 128;
	m_Volume 		= 0;
	m_VolumeAdd 	= 0;
	m_PeriodAdd 	= 0;
	m_PeriodInstAdd	= 0;
	m_TrigPosition	= 0;
	m_MixerChanges	= MOD_MIXERCHANGE_VOLUME | MOD_MIXERCHANGE_PANNING;
	m_bMuted		= false;

	m_pMixerVoice->SetVolume(0);

	SetPan(DefaultPan);

	OnInitialize();
}

// ----------------------------------------------------------------
// Function:	RetrigVoice
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::RetrigVoice()
{
	m_MixerChanges |= MOD_MIXERCHANGE_RETRIG;
	m_MixerChanges &= ~MOD_MIXERCHANGE_STOP;
}

// ----------------------------------------------------------------
// Function:	StopVoice
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::StopVoice()
{
	m_MixerChanges |= MOD_MIXERCHANGE_STOP;
	m_MixerChanges &= ~MOD_MIXERCHANGE_RETRIG;
}

// ----------------------------------------------------------------
// Function:	SetPeriod
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::SetPeriod(int Period)
{
	if (m_Period != Period)
	{
		m_Period = Period;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	SetPeriodAdd
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::SetPeriodAdd(int Add)
{
	if (m_PeriodAdd != Add)
	{
		m_PeriodAdd = Add;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	SetVolume
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::SetVolume(int Volume)
{
	Volume = FClamp(Volume, 0, 64);

	if (m_Volume != Volume || m_bMuted)
	{
		m_bMuted = false;
		m_Volume = Volume;
		m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetVolumeAdd
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::SetVolumeAdd(int Add)
{
	if (m_VolumeAdd != Add)
	{
		m_VolumeAdd = Add;
		m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPan
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::SetPan(int Pan)
{
	if (m_Pan != Pan)
	{
		m_Pan = FClamp(Pan, 0, 255);
		m_MixerChanges |= MOD_MIXERCHANGE_PANNING;
	}
}

// ----------------------------------------------------------------
// Function:	ApplyMixerChanges
// Description: N/A
// ----------------------------------------------------------------
void FMODTrack::ApplyMixerChanges(FMODFlow* pFlow, int32 MasterVolume)
{
#ifdef F_CONFIG_DEBUG
	m_MixerChanges |= MOD_MIXERCHANGE_PERIOD | MOD_MIXERCHANGE_VOLUME | MOD_MIXERCHANGE_PANNING;
#endif

	// Period
	if (m_MixerChanges & MOD_MIXERCHANGE_PERIOD && m_Period > 0)
	{
		const int Period = FMax(1, m_Period + m_PeriodAdd + m_PeriodInstAdd);
		const int SampleRate = ComputeFrequency(Period);

		m_pMixerVoice->SetSampleRate(SampleRate);
		pFlow->AddEvent(FModuleEvent::RATE, m_iChannel, SampleRate, 0);
	}

	// Volume
	if (m_MixerChanges & MOD_MIXERCHANGE_VOLUME)
	{
		if (m_bMuted == false)
		{
			const int32 ChannelVolume = ComputeChannelVolume();								// 0 - 64
			const int32 GlobalVolume = pFlow->GetGlobalVolume();							// 0 - 64
			const int32 VoiceVolume = MasterVolume * GlobalVolume * ChannelVolume >> 11;	// 0 - 128

			m_pMixerVoice->SetVolume(VoiceVolume);
			pFlow->AddEvent(FModuleEvent::VOLUME, m_iChannel, VoiceVolume, 0);
		}
		else
		{
			pFlow->AddEvent(FModuleEvent::VOLUME, m_iChannel, 0, 0);
			m_pMixerVoice->SetVolume(0);
		}
	}

	// Panning
	if (m_MixerChanges & MOD_MIXERCHANGE_PANNING)
	{
		const int ChannelPan = ComputeChannelPan();				// 0 - 255
		const int VoicePanning = ChannelPan * 128 / 255 - 64;	// Convert 0 - 255 to -64 - 64

		m_pMixerVoice->SetPan(VoicePanning);
		pFlow->AddEvent(FModuleEvent::PANNING, m_iChannel, ChannelPan, 0);
	}

	// Retrig
	if (m_MixerChanges & MOD_MIXERCHANGE_RETRIG && m_pSample)
	{
		F_ASSERT(!(m_MixerChanges & MOD_MIXERCHANGE_STOP));

		m_pMixerVoice->SetData(m_pSample->m_pData, nullptr, m_pSample->m_nSamples);
		m_pMixerVoice->SetLoopParams(m_pSample->m_LoopStart, m_pSample->m_LoopEnd);
		m_pMixerVoice->SetPlayMode((FVoice::EPlayMode)m_pSample->m_PlayMode);
		m_pMixerVoice->SetPosition(m_TrigPosition);
		m_pMixerVoice->Enable();

		pFlow->AddEvent(FModuleEvent::SAMPLE, m_iChannel, m_iInstrument, m_iSample);
		pFlow->AddEvent(FModuleEvent::START, m_iChannel, m_TrigPosition, 0);

		m_TrigPosition = 0;
	}

	// Stop
	if (m_MixerChanges & MOD_MIXERCHANGE_STOP)
	{
		F_ASSERT(!(m_MixerChanges & MOD_MIXERCHANGE_RETRIG));

		m_pMixerVoice->Disable();
		pFlow->AddEvent(FModuleEvent::STOP, m_iChannel, m_TrigPosition, 0);
	}

	m_MixerChanges = 0;
}

// ----------------------------------------------------------------
// Function:	IsPlaying
// Description: N/A
// ----------------------------------------------------------------
bool FMODTrack::IsPlaying() const
{
	return m_pMixerVoice && m_pMixerVoice->IsEnabled();
}

// ----------------------------------------------------------------
// Function:	GetMixerVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice* FMODTrack::GetMixerVoice() const
{
	return m_pMixerVoice;
}
