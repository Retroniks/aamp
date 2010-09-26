// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mod_replayer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/audio/audiodevice.h>
#include <framework/audio/mixer/mixer.h>
#include "mod_screamtracker3.h"
#include "mod_fasttracker2.h"
#include "mod_protracker.h"
#include "mod_replayer.h"
#include "mod_track.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMODReplayer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMODReplayer::FMODReplayer(FAudioDevice* pAudioDevice)
{
	m_bPlaying = false;
	m_nTracks = 0;
	m_pMod = 0x0;
	m_pMixer = 0x0;
	m_pAudioDevice = pAudioDevice;

	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		m_Tracks[i] = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FMODReplayer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMODReplayer::~FMODReplayer()
{
	StopPlayback();
	ReleaseTracks();
	ReleaseInternalChannels();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateTracks
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::AllocateTracks()
{
	for (int i = 0; i < m_nTracks; i++)
	{
		F_ASSERT(m_Tracks[i] == 0x0);

#if defined MODULE_MOD || defined MODULE_MTM
		if (m_pMod->m_PlayerEmulation == MOD_EMULATION_PT)
			m_Tracks[i] = FNew FMODTrack_ProTracker;
#endif

#ifdef MODULE_S3M
		if (m_pMod->m_PlayerEmulation == MOD_EMULATION_ST3)
			m_Tracks[i] = FNew FMODTrack_ScreamTracker3;
#endif

#if defined MODULE_MOD || defined MODULE_XM
		if (m_pMod->m_PlayerEmulation == MOD_EMULATION_FT2)
			m_Tracks[i] = FNew FMODTrack_FastTracker2;
#endif

		F_ASSERT(m_Tracks[i] != 0x0);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseTracks
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::ReleaseTracks()
{
	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		F_SAFEDELETE(m_Tracks[i]);

	m_nTracks = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateInternalChannels
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::AllocateInternalChannels()
{
	F_ASSERT(m_pMixer == 0x0);
	m_pMixer = m_pAudioDevice->CreateVoicePool(m_nTracks);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseInternalChannels
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::ReleaseInternalChannels()
{
	if (m_pMixer)
	{
		m_pAudioDevice->DestroyVoicePool(m_pMixer);
		m_pMixer = 0x0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StartPlayback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::StartPlayback(FMODSong* pModule, bool bLooped)
{
	StopPlayback();
	ReleaseTracks();
	ReleaseInternalChannels();

	m_pMod = pModule;
	m_bLooped = bLooped;

	if (IsReady())
	{
		m_BPM = m_pMod->m_InitialBPM;
		m_Speed = m_pMod->m_InitialSpeed;
		m_nTracks = m_pMod->GetNumTracks();
		m_GlobalVolume = 64;
		m_MasterVolume = 64;

		m_Tick = 0;
		m_CurrentRow = 0;
		m_iCurrentPattern = m_pMod->m_PatternOrders[0];
		m_iCurrentPosition = 0;
		m_PatternDelay = 0;

		AllocateTracks();
		AllocateInternalChannels();

		for (int i = 0; i < m_nTracks; i++)
		{
			m_Tracks[i]->Initialize(m_pMod, this, &m_pMixer->GetVoice(i), m_pMod->m_InitialPan[i]);
		}

		m_bPlaying = true;

		m_pAudioDevice->SetMusic(this);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StopPlayback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::StopPlayback()
{
	m_bPlaying = false;

	if (m_pMixer)
	{
		m_pAudioDevice->SetMusic(0x0);

		for (int i = 0; i < m_nTracks; i++)
			m_Tracks[i]->StopSample();

		ReleaseTracks();
//		ReleaseInternalChannels();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PausePlayback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::PausePlayback()
{
	if (IsReady())
		m_bPlaying = !m_bPlaying;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	NextPattern
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::NextPattern()
{
	// End of song?
	int LastPosition = m_pMod->m_nOrders;

	if (++m_iCurrentPosition >= LastPosition)
	{
		m_iCurrentPosition = m_pMod->m_iRestartPosition;

		if (!m_bLooped)
			StopPlayback();
	}

	m_iCurrentPattern = m_pMod->m_PatternOrders[m_iCurrentPosition];
	m_CurrentRow = 0;

	if (m_iCurrentPattern >= m_pMod->m_nPatterns)
		StopPlayback();

	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->ResetPatternRepeat();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnTick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::OnTick()
{
	if (m_bPlaying)
	{
		if (m_Tick == 0)
		{
			if (m_PatternDelay == 0)
				ProcessRow();
			else
				m_PatternDelay--;
		}
		else
			ProcessEffects();

		if (++m_Tick >= m_Speed)
			m_Tick = 0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProcessRow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::ProcessRow()
{
	m_PatternEffect = -1;

	// End of pattern?
	if (m_CurrentRow >= m_pMod->m_pPatterns[m_iCurrentPattern].m_Length)
		NextPattern();

	if (!m_bPlaying)
		return;

	// Process each channel/track
	int CurrentNote = m_CurrentRow * m_nTracks;

	for (int i = 0; i < m_nTracks; i++)
	{
		const FMODSong::LNote& Note = m_pMod->m_pPatterns[m_iCurrentPattern].GetNote(CurrentNote++);
		m_Tracks[i]->HandleNote(Note);
	}

	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->ApplyMixerChanges();

	// Step
	m_CurrentRow++;

	// Pattern Effects
	switch (m_PatternEffect)
	{
		case -1:
			break;

		case MOD_PATTERNEFFECT_JUMP:
			if (m_PatternEffectParam < m_pMod->m_nOrders)
			{
				m_CurrentRow = 0;
				m_iCurrentPosition = m_PatternEffectParam;
				m_iCurrentPattern = m_pMod->m_PatternOrders[m_iCurrentPosition];
			}
			break;

		case MOD_PATTERNEFFECT_BREAK:
			if (IsLastPattern())
			{
				m_iCurrentPosition = 0;
				m_iCurrentPattern = m_pMod->m_PatternOrders[0];
			}
			else
				NextPattern();

			m_CurrentRow = m_PatternEffectParam;
			break;

		case MOD_PATTERNEFFECT_LOOP:
			m_CurrentRow = m_PatternEffectParam;
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProcessEffects
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::ProcessEffects()
{
	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->UpdateEffects(m_Tick);

	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->ApplyMixerChanges();
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsLastPattern
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FMODReplayer::IsLastPattern() const
{
	return m_iCurrentPosition == m_pMod->m_nOrders - 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMasterVolume
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMODReplayer::SetMasterVolume(uint8 Volume)
{
	m_MasterVolume = Volume;

	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->FlagMixerChange(FMODTrack::MIXERCHANGE_VOLUME);
}
