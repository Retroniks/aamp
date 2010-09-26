// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_track.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/audio/audiodevice.h>
#include <framework/audio/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_tables.h"
#include "mod_track.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::Initialize(FMODSong* pModule, FMODReplayer* pPlayer, FVoice* pChannel, int DefaultPan)
{
	m_pModule = pModule;
	m_pPlayer = pPlayer;
	m_pMixerVoice = pChannel;

	Reset();
	SetPan(DefaultPan);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::Reset()
{
	m_NoteNumber	= -1;
	m_iInstrument	= -1;
	m_pInstrument	= 0x0;
	m_pSample		= 0x0;
	m_Period 		= 0;
	m_Pan			= 128;
	m_Volume 		= 0;
	m_VolumeAdd 	= 0;
	m_PeriodAdd 	= 0;
	m_PeriodInstAdd	= 0;
	m_TrigPosition	= 0;
	m_MixerChanges		= MIXERCHANGE_VOLUME | MIXERCHANGE_PAN;
	m_bMuted		= false;

	m_pMixerVoice->SetVolume(0);

	OnReset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPlayerGlobalVolume
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::SetPlayerGlobalVolume(int v)
{
	for (int i = 0; i < m_pPlayer->m_nTracks; i++)
		m_pPlayer->m_Tracks[i]->FlagMixerChange(MIXERCHANGE_VOLUME);

	m_pPlayer->m_GlobalVolume = FClamp(v, 0, 64);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StopSample
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::StopSample()
{
	if (m_pMixerVoice)
		m_pMixerVoice->Disable();

	m_MixerChanges &= ~MIXERCHANGE_RETRIG;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPeriod
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::SetPeriod(int Period)
{
	m_Period = Period;
	m_MixerChanges |= MIXERCHANGE_PERIOD;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPeriodAdd
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::SetPeriodAdd(int Add)
{
	m_PeriodAdd = Add;
	m_MixerChanges |= MIXERCHANGE_PERIOD;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVolume
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::SetVolume(int Volume)
{
	m_bMuted = false;
	m_Volume = FClamp(Volume, 0, 64);
	m_MixerChanges |= MIXERCHANGE_VOLUME;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVolumeAdd
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::SetVolumeAdd(int Add)
{
	m_VolumeAdd = Add;
	m_MixerChanges |= MIXERCHANGE_VOLUME;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPan
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::SetPan(int Pan)
{
	m_Pan = FClamp(Pan, 0, 255);
	m_MixerChanges |= MIXERCHANGE_PAN;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ApplyMixerChanges
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::ApplyMixerChanges()
{
	// Period
	if (m_MixerChanges & MIXERCHANGE_PERIOD && m_Period > 0)
	{
		int Period = FMax(1, m_Period + m_PeriodAdd + m_PeriodInstAdd);

		m_pMixerVoice->SetSampleRate(ComputeFrequency(Period));
	}

	// Volume
	if (m_MixerChanges & MIXERCHANGE_VOLUME)
	{
		if (m_bMuted == false)
		{
			int32 ChannelVolume	= ComputeChannelVolume();								// 0 - 64
			int32 MasterVolume	= m_pPlayer->m_MasterVolume;							// 0 - 64
			int32 GlobalVolume	= m_pPlayer->m_GlobalVolume;							// 0 - 64
			int32 MixerVolume	= MasterVolume * GlobalVolume * ChannelVolume >> 11;	// 0 - 128

			m_pMixerVoice->SetVolume(MixerVolume);
		}
		else
			m_pMixerVoice->SetVolume(0);
	}

	// Pan
	if (m_MixerChanges & MIXERCHANGE_PAN)
	{
		int ChannelPan	= ComputeChannelPan();			// 0 - 255
		int MixerPan	= ChannelPan * 128 / 255 - 64;	// Convert 0 - 255 to -64 - 64

		m_pMixerVoice->SetPan(MixerPan);
	}

	// Retrig
	if (m_MixerChanges & MIXERCHANGE_RETRIG && m_pSample)
	{
		m_pMixerVoice->SetData(m_pSample->m_pData, 0x0, m_pSample->m_nSamples);
		m_pMixerVoice->SetLoopParams(m_pSample->m_LoopStart, m_pSample->m_LoopEnd);
		m_pMixerVoice->SetPlayMode((FVoice::EPlayMode)m_pSample->m_PlayMode);
		m_pMixerVoice->SetPosition(m_TrigPosition);
		m_pMixerVoice->Enable();

		m_TrigPosition = 0;
	}

	m_MixerChanges = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ResetPatternRepeat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODTrack::ResetPatternRepeat()
{
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPlaying
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FMODTrack::IsPlaying() const
{
	return m_pMixerVoice && m_pMixerVoice->IsEnabled();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMixerVoice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FVoice* FMODTrack::GetMixerVoice() const
{
	return m_pMixerVoice;
}
