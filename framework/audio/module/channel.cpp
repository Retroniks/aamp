// ----------------------------------------------------------------
// File: module_channel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiokit.h>
#include <framework/audio/mixer/mixer.h>
#include "module.h"
#include "tables.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Initialize(CModule *pModule, CMixerVoice *pChannel)
{
	m_pModule = pModule;
	m_pMixerVoice = pChannel;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Reset()
{
	m_pMixerVoice->SetVolume(0);
	m_NoteNumber		= -1;
	m_iInstrument		= -1;
	m_pActiveInstrument = 0x0;
	m_pActiveSample		= 0x0;
	m_Period 			= 0;
	m_Volume 			= 0;
	m_VolumeAdd 		= 0;
	m_PeriodAdd 		= 0;
	m_PeriodInstAdd		= 0;
	m_Changes			= CHANGE_VOLUME | CHANGE_PAN;
	m_Muted				= false;

	if (m_pModule->m_Flags & FLAG_RESET_PAN)
		m_Pan = 128;

	OnReset();
}

// ----------------------------------------------------------------
// Name:		SetModuleGlobalVolume
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetModuleGlobalVolume(int v)
{
	for (int k = 0; k < m_pModule->m_Channels.GetLength(); k++)
		m_pModule->m_Channels[k]->ReportChange(CHANGE_VOLUME);

	m_pModule->m_GlobalVolume = Clamp(v, 0, 64);
}

// ----------------------------------------------------------------
// Name:		SetSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetSample(CSample *pSample)
{
	// Assign data
	m_pMixerVoice->SetData(pSample->m_pData, 0x0, pSample->m_DataLength);
	m_pMixerVoice->SetPlayMode(pSample->m_PlayMode);
	m_pMixerVoice->SetLoopStart(pSample->m_LoopStart);
	m_pMixerVoice->SetLoopEnd(pSample->m_LoopEnd);
}

// ----------------------------------------------------------------
// Name:		SetPeriod
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPeriod(int Period)
{
	m_Period = Period;
	m_Changes |= CHANGE_PERIOD;
}

// ----------------------------------------------------------------
// Name:		SetPeriodAdd
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPeriodAdd(int Add)
{
	m_PeriodAdd = Add;
	m_Changes |= CHANGE_PERIOD;
}

// ----------------------------------------------------------------
// Name:		SetVolume
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetVolume(int Volume)
{
	m_Muted = false;
	m_Volume = Clamp(Volume, 0, 64);
	m_Changes |= CHANGE_VOLUME;
}

// ----------------------------------------------------------------
// Name:		SetVolumeAdd
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetVolumeAdd(int Add)
{
	m_VolumeAdd = Add;
	m_Changes |= CHANGE_VOLUME;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPan(int Pan)
{
	m_Pan = Clamp(Pan, 0, 255);
	m_Changes |= CHANGE_PAN;
}

// ----------------------------------------------------------------
// Name:		TriggSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::TriggSample()
{
	if (m_pMixerVoice->GetData(0))
	{
		m_pMixerVoice->ResetPosition();
		m_pMixerVoice->Enable();
	}
}

// ----------------------------------------------------------------
// Name:		StopSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::StopSample()
{
	m_pMixerVoice->Disable();
}

// ----------------------------------------------------------------
// Name:		ApplyMixerChanges
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ApplyMixerChanges()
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
		if (m_Muted == false)
		{
			int32 ChannelVolume	= ComputeChannelVolume();								// 0 - 64
			int32 MasterVolume	= m_pModule->m_MasterVolume;							// 0 - 64
			int32 GlobalVolume	= m_pModule->m_GlobalVolume;							// 0 - 64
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

	m_Changes = 0;
}			

// ----------------------------------------------------------------
// Name:		ProcessNote
// Description: None
// ----------------------------------------------------------------
/*
void CModule::CChannel::ProcessNote(const CNote &Note)
{
	int16 Period = 0;

	// Instrument number
	if (m_Note.m_iInstrument != -1)
		OnInstrumentNumber();

	// Note number
	if (m_Note.m_Note != -1 && m_Note.m_Note != NOTE_KEYOFF && m_iInstrument != -1)
	{
		m_NoteNumber = Note.m_Note;
		Period = OnNote();
	}

	// Handle Key Off
	if (IsKeyOff())
		HandleKeyOff();
	else if (m_Note.m_iInstrument != -1)
		ResetInstrument();

	// Effects
	OnNewRow(Note, Period);
}
*/

// ----------------------------------------------------------------
// Name:		ResetPatternRepeat
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetPatternRepeat()
{
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;
}
