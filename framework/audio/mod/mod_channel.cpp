// ----------------------------------------------------------------
// File: mod_channel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_channel.h"
#include "mod_util.h"

// ----------------------------------------------------------------
// Function:	FModuleChannel
// Description: N/A
// ----------------------------------------------------------------
FModuleChannel::FModuleChannel()
{
	m_pSong			= nullptr;
	m_iChannel		= 0;
	m_NoteNumber	= -1;
	m_iInstrument	= -1;
	m_iSample		= -1;
	m_pInstrument	= nullptr;
	m_pSample		= nullptr;
	m_Period 		= 0;
	m_Volume 		= 0;
	m_VolumeAdd 	= 0;
	m_Panning		= 128;
	m_PeriodAdd 	= 0;
	m_PeriodInstAdd	= 0;
	m_TrigPosition	= 0;
	m_MixerChanges	= MOD_MIXERCHANGE_VOLUME | MOD_MIXERCHANGE_PANNING;
	m_bMuted		= false;
	m_bPlaying		= false;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::Initialize(const FModuleSong* pSong, int iChannel)
{
	m_pSong			= pSong;
	m_iChannel		= iChannel;
}

// ----------------------------------------------------------------
// Function:	RetrigVoice
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::RetrigVoice()
{
	m_MixerChanges |= MOD_MIXERCHANGE_RETRIG;
	m_MixerChanges &= ~MOD_MIXERCHANGE_STOP;
	m_bPlaying = true;
}

// ----------------------------------------------------------------
// Function:	StopVoice
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::StopVoice()
{
	if (m_bPlaying)
	{
		m_MixerChanges |= MOD_MIXERCHANGE_STOP;
		m_bPlaying = false;
	}

	m_MixerChanges &= ~MOD_MIXERCHANGE_RETRIG;
}

// ----------------------------------------------------------------
// Function:	SetMuted
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::SetMuted(bool bMuted)
{
	if (bMuted != m_bMuted)
	{
		m_bMuted = bMuted;
		m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetVolume
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::SetVolume(int Volume)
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
void FModuleChannel::SetVolumeAdd(int Add)
{
	if (m_VolumeAdd != Add)
	{
		m_VolumeAdd = Add;
		m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPanning
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPanning(int Panning)
{
	if (m_Panning != Panning)
	{
		m_Panning = FClamp(Panning, 0, 255);
		m_MixerChanges |= MOD_MIXERCHANGE_PANNING;
	}
}

// ----------------------------------------------------------------
// Function:	SetPeriod
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPeriod(int Period)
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
void FModuleChannel::SetPeriodAdd(int Add)
{
	if (m_PeriodAdd != Add)
	{
		m_PeriodAdd = Add;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	SetPeriodInstrumentAdd
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPeriodInstrumentAdd(int Add)
{
	if (m_PeriodInstAdd != Add)
	{
		m_PeriodInstAdd = Add;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	ApplyMixerChanges
// Description: N/A
// ----------------------------------------------------------------
void FModuleChannel::ApplyMixerChanges(FMODFlow* pFlow)
{
#ifdef F_CONFIG_DEBUG
	m_MixerChanges |= MOD_MIXERCHANGE_PERIOD | MOD_MIXERCHANGE_VOLUME | MOD_MIXERCHANGE_PANNING;
#endif

	// Period
	if (m_MixerChanges & MOD_MIXERCHANGE_PERIOD && m_Period > 0)
	{
		const int Period = FMax(1, m_Period + m_PeriodAdd + m_PeriodInstAdd);
		const int SampleRate = ComputeFrequency(Period);

		pFlow->AddEvent(FModuleEvent::RATE, m_iChannel, SampleRate, 0);
	}

	// Volume
	if (m_MixerChanges & MOD_MIXERCHANGE_VOLUME)
	{
		if (!m_bMuted)
		{
			const int32 ChannelVolume = ComputeChannelVolume();				// 0 - 64
			const int32 GlobalVolume = pFlow->GetGlobalVolume();			// 0 - 64
			const int32 VoiceVolume = GlobalVolume * ChannelVolume >> 5;	// 0 - 128

			pFlow->AddEvent(FModuleEvent::VOLUME, m_iChannel, VoiceVolume, 0);
		}
		else
			pFlow->AddEvent(FModuleEvent::VOLUME, m_iChannel, 0, 0);
	}

	// Panning
	if (m_MixerChanges & MOD_MIXERCHANGE_PANNING)
	{
		const int ChannelPan = ComputeChannelPan();							// 0 - 255
		const int VoicePanning = ChannelPan * 128 / 255 - 64;				// Convert 0 - 255 to -64 - 64

		pFlow->AddEvent(FModuleEvent::PANNING, m_iChannel, ChannelPan, 0);
	}

	// Retrig
	if (m_MixerChanges & MOD_MIXERCHANGE_RETRIG && m_pSample)
	{
		F_ASSERT(!(m_MixerChanges & MOD_MIXERCHANGE_STOP));

		pFlow->AddEvent(FModuleEvent::SAMPLE, m_iChannel, m_iInstrument, m_iSample);
		pFlow->AddEvent(FModuleEvent::START, m_iChannel, m_TrigPosition, 0);

		m_TrigPosition = 0;
	}

	// Stop
	if (m_MixerChanges & MOD_MIXERCHANGE_STOP)
	{
		F_ASSERT(!(m_MixerChanges & MOD_MIXERCHANGE_RETRIG));
		pFlow->AddEvent(FModuleEvent::STOP, m_iChannel, m_TrigPosition, 0);
	}

	m_MixerChanges = 0;
}
