// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: modplayer.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/audio/audiodevice.h>
#include <framework/audio/mixer/mixer.h>
#include "screamtracker3.h"
#include "fasttracker2.h"
#include "protracker.h"
#include "modplayer.h"
#include "track.h"

using namespace NFramework;
using namespace NAudioKit;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CModulePlayer::CModulePlayer(CAudioDevice *pAudioDevice)
{
	m_bPlaying = false;
	m_nTracks = 0;
	m_pModule = 0x0;
	m_pMixer = 0x0;
	m_pAudioDevice = pAudioDevice;

	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		m_Tracks[i] = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CModulePlayer::~CModulePlayer()
{
	StopPlayback();
	ReleaseTracks();
	ReleaseInternalChannels();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateTracks
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::AllocateTracks()
{
	for (int i = 0; i < m_nTracks; i++)
	{
		FW_ASSERT(m_Tracks[i] == 0x0);

#if defined MODULE_MOD || defined MODULE_MTM
		if (m_pModule->m_PlayerEmulation == MOD_EMULATION_PT)
			m_Tracks[i] = new CProTrackerTrack;
#endif

#ifdef MODULE_S3M
		if (m_pModule->m_PlayerEmulation == MOD_EMULATION_ST3)
			m_Tracks[i] = new CScreamTracker3Track;
#endif

#if defined MODULE_MOD || defined MODULE_XM
		if (m_pModule->m_PlayerEmulation == MOD_EMULATION_FT2)
			m_Tracks[i] = new CFastTracker2Track;
#endif

		FW_ASSERT(m_Tracks[i] != 0x0);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseTracks
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::ReleaseTracks()
{
	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		FW_SAFEDELETE(m_Tracks[i]);

	m_nTracks = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AllocateInternalChannels
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::AllocateInternalChannels()
{
	FW_ASSERT(m_pMixer == 0x0);
	m_pMixer = m_pAudioDevice->CreateMixerBoard(m_nTracks);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReleaseInternalChannels
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::ReleaseInternalChannels()
{
	if (m_pMixer)
	{
		m_pAudioDevice->DestroyMixerBoard(m_pMixer);
		m_pMixer = 0x0;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StartPlayback
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::StartPlayback(CModule *pModule, bool bLooped)
{
	StopPlayback();
	ReleaseTracks();
	ReleaseInternalChannels();

	m_pModule = pModule;
	m_bLooped = bLooped;

	if (IsReady())
	{
		m_BPM = m_pModule->m_InitialBPM;
		m_Speed = m_pModule->m_InitialSpeed;
		m_nTracks = m_pModule->GetNumTracks();
		m_GlobalVolume = 64;
		m_MasterVolume = 64;

		m_Tick = 0;
		m_CurrentRow = 0;
		m_CurrentPattern = m_pModule->m_PatternOrders[0];
		m_CurrentPosition = 0;
		m_PatternDelay = 0;

		AllocateTracks();
		AllocateInternalChannels();

		for (int i = 0; i < m_nTracks; i++)
		{
			m_Tracks[i]->Initialize(m_pModule, this, &m_pMixer->GetVoice(i), m_pModule->m_InitialPan[i]);
		}

		m_bPlaying = true;

		m_pAudioDevice->SetMusicCallback(this);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StopPlayback
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::StopPlayback()
{
	m_bPlaying = false;
	
	if (m_pMixer)
	{
		m_pAudioDevice->SetMusicCallback(0x0);

		for (int i = 0; i < m_nTracks; i++)
			m_Tracks[i]->StopSample();

		ReleaseTracks();
//		ReleaseInternalChannels();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PausePlayback
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::PausePlayback()
{
	if (IsReady())
		m_bPlaying = !m_bPlaying;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	JumpToNextPattern
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::JumpToNextPattern()
{
	// End of song?
	int LastPosition = m_pModule->m_nOrders;

	if (++m_CurrentPosition >= LastPosition)
	{
		m_CurrentPosition = m_pModule->m_RestartPosition;

		if (!m_bLooped)
			StopPlayback();
	}

	m_CurrentPattern = m_pModule->m_PatternOrders[m_CurrentPosition];
	m_CurrentRow = 0;

	if (m_CurrentPattern >= m_pModule->m_nPatterns)
		StopPlayback();

	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->ResetPatternRepeat();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PlayTick
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::PlayTick()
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
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::ProcessRow()
{
	m_PatternEffect = -1;

	// End of pattern?
	if (m_CurrentRow >= m_pModule->m_pPatterns[m_CurrentPattern].m_Length)
		JumpToNextPattern();

	if (!m_bPlaying)
		return;

	// Process each channel/track
	int CurrentNote = m_CurrentRow * m_nTracks;

	for (int i = 0; i < m_nTracks; i++)
	{
		const CModule::CNote &Note = m_pModule->m_pPatterns[m_CurrentPattern].GetNote(CurrentNote++);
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
			if (m_PatternEffectParam < m_pModule->m_nOrders)
			{
				m_CurrentRow = 0;
				m_CurrentPosition = m_PatternEffectParam;
				m_CurrentPattern = m_pModule->m_PatternOrders[m_CurrentPosition];
			}
			break;

		case MOD_PATTERNEFFECT_BREAK:
			if (IsLastPattern())
			{
				m_CurrentPosition = 0;
				m_CurrentPattern = m_pModule->m_PatternOrders[0];
			}
			else
				JumpToNextPattern();

			m_CurrentRow = m_PatternEffectParam;
			break;

		case MOD_PATTERNEFFECT_LOOP:
			m_CurrentRow = m_PatternEffectParam;
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProcessEffects
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CModulePlayer::ProcessEffects()
{
	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->UpdateEffects(m_Tick);

	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->ApplyMixerChanges();
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsLastPattern
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CModulePlayer::IsLastPattern() const
{
	return m_CurrentPosition == m_pModule->m_nOrders - 1;
}
