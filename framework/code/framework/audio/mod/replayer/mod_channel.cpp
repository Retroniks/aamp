// ----------------------------------------------------------------
// File: mod_channel.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_channel.h"
#include "mod_util.h"

// ----------------------------------------------------------------
// Function:	FModuleChannel
// Description:	N/A
// ----------------------------------------------------------------
FModuleChannel::FModuleChannel()
{
	m_pSong = nullptr;
	m_pSample = nullptr;
	m_pInstrument = nullptr;
	m_iChannel = 0;
	m_iLastInstrument = -1;
	m_iActiveInstrument = -1;
	m_iActiveSample = -1;
	m_PrevEffect = 0;
	m_PrevEffectParam = 0;
	m_TrigPosition = 0;
	m_Period = 0;
	m_PeriodAdd = 0;
	m_PeriodAdd2 = 0;
	m_MixerChanges = F_MOD_MIXERCHANGE_VOLUME;
	m_Panning = 128;
	m_Volume = 0;
	m_VolumeAdd = 0;
	m_bMuted = false;
	m_bPlaying = false;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::Initialize(const FModuleSong* pSong, int iChannel)
{
	F_ASSERT(iChannel >= 0 && iChannel < F_MOD_MAX_CHANNELS);

	m_pSong = pSong;
	m_iChannel = uint8(iChannel);
}

// ----------------------------------------------------------------
// Function:	RetrigVoice
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::RetrigVoice()
{
	// Global volume is deferred in ST3. This will include any changes to global volume.
	if (m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
		m_MixerChanges |= F_MOD_MIXERCHANGE_VOLUME;

	m_MixerChanges |= F_MOD_MIXERCHANGE_RETRIG;
	m_MixerChanges &= ~(F_MOD_MIXERCHANGE_STOP | F_MOD_MIXERCHANGE_RESUME);
	m_bPlaying = true;
}

// ----------------------------------------------------------------
// Function:	StopVoice
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::StopVoice()
{
	if (m_bPlaying)
	{
		m_MixerChanges |= F_MOD_MIXERCHANGE_STOP;
		m_bPlaying = false;
	}

	m_MixerChanges &= ~(F_MOD_MIXERCHANGE_RETRIG | F_MOD_MIXERCHANGE_RESUME);
}

// ----------------------------------------------------------------
// Function:	ResumeVoice
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::ResumeVoice()
{
	if (!m_bPlaying)
	{
		m_MixerChanges |= F_MOD_MIXERCHANGE_RESUME;
		m_MixerChanges &= ~(F_MOD_MIXERCHANGE_STOP | F_MOD_MIXERCHANGE_RETRIG);
	}
}

// ----------------------------------------------------------------
// Function:	ApplyMixerChanges
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::ApplyMixerChanges(const FModuleState* pState, FModuleFrame& rFrame)
{
#ifdef F_DEBUG
	// Good way to detect mixer state bugs, but it breaks global volume in ST3 which is broken by design
//	m_MixerChanges |= F_MOD_MIXERCHANGE_PERIOD | F_MOD_MIXERCHANGE_VOLUME | F_MOD_MIXERCHANGE_PANNING;
#endif

	// Period
	if (m_MixerChanges & F_MOD_MIXERCHANGE_PERIOD && m_Period > 0)
		rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::RATE, m_iChannel, ComputeFinalFrequency(), 0));

	// Volume
	if (m_MixerChanges & F_MOD_MIXERCHANGE_VOLUME)
	{
		if (!m_bMuted)
		{
			int VolumeL;												// 0 - 8192
			int VolumeR;												// 0 - 8192
			ComputeFinalVolume(VolumeL, VolumeR);

			const int GlobalVolume = pState->GetGlobalVolume();			// 0 - 64
			const int FinalVolumeL = GlobalVolume * VolumeL >> 6;		// 0 - 8192
			const int FinalVolumeR = GlobalVolume * VolumeR >> 6;		// 0 - 8192

			rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::VOLUME, m_iChannel, FinalVolumeL, FinalVolumeR));
		}
		else
			rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::VOLUME, m_iChannel, 0, 0));
	}

	// Retrig
	if (m_MixerChanges & F_MOD_MIXERCHANGE_RETRIG && m_pSample)
	{
		F_ASSERT(!(m_MixerChanges & F_MOD_MIXERCHANGE_STOP));

		rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::SAMPLE, m_iChannel, m_iActiveInstrument, m_iActiveSample));
		rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::START, m_iChannel, m_TrigPosition, 0));

		m_TrigPosition = 0;
	}

	// Stop
	if (m_MixerChanges & F_MOD_MIXERCHANGE_STOP)
	{
		F_ASSERT(!(m_MixerChanges & F_MOD_MIXERCHANGE_RETRIG));
		rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::STOP, m_iChannel, 0, 0));
	}

	// Resume
	if (m_MixerChanges & F_MOD_MIXERCHANGE_RESUME)
	{
		F_ASSERT(!(m_MixerChanges & F_MOD_MIXERCHANGE_STOP));
		rFrame.m_Events.PushBack(FModuleEvent(FModuleEvent::RESUME, m_iChannel, 0, 0));
	}

	m_MixerChanges = 0;
}

// ----------------------------------------------------------------
// Function:	SetMuted
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetMuted(bool bMuted)
{
	if (bMuted != m_bMuted)
	{
		m_bMuted = bMuted;
		m_MixerChanges |= F_MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetVolume
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetVolume(int Volume)
{
	Volume = FClamp(Volume, 0, 64);

	if (m_Volume != Volume || m_bMuted)
	{
		m_bMuted = false;
		m_Volume = Volume;
		m_MixerChanges |= F_MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetVolumeAdd
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetVolumeAdd(int Add)
{
	if (m_VolumeAdd != Add)
	{
		m_VolumeAdd = Add;
		m_MixerChanges |= F_MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPanning
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPanning(int Panning)
{
	Panning = FClamp(Panning, 0, 255);

	if (m_Panning != Panning)
	{
		m_Panning = uint8(Panning);
		m_MixerChanges |= F_MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPeriod
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPeriod(int Period)
{
	F_ASSERT(Period >= 0);

	if (m_Period != Period)
	{
		m_Period = Period;
		m_MixerChanges |= F_MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	SetPeriodAdd
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPeriodAdd(int Add)
{
	if (m_PeriodAdd != Add)
	{
		m_PeriodAdd = Add;
		m_MixerChanges |= F_MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	SetPeriodAdd2
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetPeriodAdd2(int Add)
{
	if (m_PeriodAdd2 != Add)
	{
		m_PeriodAdd2 = Add;
		m_MixerChanges |= F_MOD_MIXERCHANGE_PERIOD;
	}
}

// ----------------------------------------------------------------
// Function:	SetActiveInstrumentSample
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetActiveInstrumentSample(int iInstrument, int iSample)
{
	F_ASSERT(m_pSong->IsValidInstrument(iInstrument));
	F_ASSERT(m_pSong->GetInstrument(iInstrument).IsValidSampleIndex(iSample));

	m_iActiveInstrument = iInstrument;
	m_pInstrument = &m_pSong->GetInstrument(iInstrument);

	m_iActiveSample = iSample;
	m_pSample = &m_pInstrument->GetSample(iSample);
}

// ----------------------------------------------------------------
// Function:	SetActiveInstrumentSampleFromNote
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::SetActiveInstrumentSampleFromNote(int iInstrument, int Note)
{
	F_ASSERT(m_pSong->IsValidNote(iInstrument, Note));

	m_iActiveInstrument = iInstrument;
	m_pInstrument = &m_pSong->GetInstrument(iInstrument);

	m_iActiveSample = m_pInstrument->GetSampleIndexForNote(Note);
	m_pSample = &m_pInstrument->GetSample(m_iActiveSample);
}

// ----------------------------------------------------------------
// Function:	ClearActiveInstrumentSample
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel::ClearActiveInstrumentSample()
{
	m_iActiveInstrument = -1;
	m_iActiveSample = -1;

	m_pInstrument = nullptr;
	m_pSample = nullptr;
}
