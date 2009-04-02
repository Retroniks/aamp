// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: track.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/audio/audiodevice.h>
#include <framework/audio/mixer/mixer.h>
#include "modplayer.h"
#include "modtables.h"
#include "track.h"

using namespace NFramework;
using namespace NAudioKit;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::Initialize(CModule *pModule, CModulePlayer *pPlayer, CVoice *pChannel, int DefaultPan)
{
	m_pModule = pModule;
	m_pPlayer = pPlayer;
	m_pMixerVoice = pChannel;

	Reset();
	SetPan(DefaultPan);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::Reset()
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
	m_Changes		= CHANGE_VOLUME | CHANGE_PAN;
	m_bMuted			= false;

	m_pMixerVoice->SetVolume(0);

	OnReset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPlayerGlobalVolume
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::SetPlayerGlobalVolume(int v)
{
	for (int i = 0; i < m_pPlayer->m_nTracks; i++)
		m_pPlayer->m_Tracks[i]->ReportChange(CHANGE_VOLUME);

	m_pPlayer->m_GlobalVolume = Clamp(v, 0, 64);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StopSample
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::StopSample()
{
	if (m_pMixerVoice)
		m_pMixerVoice->Disable();

	m_Changes &= ~CHANGE_RETRIG;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPeriod
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::SetPeriod(int Period)
{
	m_Period = Period;
	m_Changes |= CHANGE_PERIOD;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPeriodAdd
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::SetPeriodAdd(int Add)
{
	m_PeriodAdd = Add;
	m_Changes |= CHANGE_PERIOD;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVolume
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::SetVolume(int Volume)
{
	m_bMuted = false;
	m_Volume = Clamp(Volume, 0, 64);
	m_Changes |= CHANGE_VOLUME;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetVolumeAdd
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::SetVolumeAdd(int Add)
{
	m_VolumeAdd = Add;
	m_Changes |= CHANGE_VOLUME;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetPan
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::SetPan(int Pan)
{
	m_Pan = Clamp(Pan, 0, 255);
	m_Changes |= CHANGE_PAN;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ApplyMixerChanges
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::ApplyMixerChanges()
{
	// Period
	if (m_Changes & CHANGE_PERIOD && m_Period > 0)
	{
		int Period = Max(1, m_Period + m_PeriodAdd + m_PeriodInstAdd);

		m_pMixerVoice->SetSampleRate(ComputeFrequency(Period));
	}

	// Volume
	if (m_Changes & CHANGE_VOLUME)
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
	if (m_Changes & CHANGE_PAN)
	{
		int ChannelPan	= ComputeChannelPan();			// 0 - 255
		int MixerPan	= ChannelPan * 128 / 255 - 64;	// Convert 0 - 255 to -64 - 64

		m_pMixerVoice->SetPan(MixerPan);
	}

	// Retrig
	if (m_Changes & CHANGE_RETRIG && m_pSample)
	{
		m_pMixerVoice->SetData(m_pSample->m_pData, 0x0, m_pSample->m_nSamples);
		m_pMixerVoice->SetLoopParams(m_pSample->m_LoopStart, m_pSample->m_LoopEnd);
		m_pMixerVoice->SetPlayMode((CVoice::EPlayMode)m_pSample->m_PlayMode);
		m_pMixerVoice->SetPosition(m_TrigPosition);
		m_pMixerVoice->Enable();

		m_TrigPosition = 0;
	}

	m_Changes = 0;
}			

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ResetPatternRepeat
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTrack::ResetPatternRepeat()
{
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPlaying
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CTrack::IsPlaying() const
{
	return m_pMixerVoice && m_pMixerVoice->IsEnabled();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMixerVoice
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CVoice* CTrack::GetMixerVoice() const
{
	return m_pMixerVoice;
}
