// ----------------------------------------------------------------
// File: player.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiokit.h>
#include <framework/audio/mixer/mixer.h>
#include "track.h"
#include "protracker.h"
#include "fasttracker2.h"
#include "screamtracker3.h"
#include "player.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModulePlayer::CModulePlayer()
{
	m_Playing = false;
	m_NumTracks = 0;
	m_pModule = 0x0;
	m_pMixerVoices = 0x0;

	for (int i = 0; i < MAX_TRACKS; i++)
		m_Tracks[i] = 0x0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModulePlayer::~CModulePlayer()
{
	ReleaseTracks();
	ReleaseInternalChannels();
}

// ----------------------------------------------------------------
// Name:		AllocateTracks
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::AllocateTracks()
{
	ReleaseTracks();

	for (int i = 0; i < m_NumTracks; i++)
	{
		m_Tracks[i] = 0x0;

#if defined(MODULE_MOD) || defined(MODULE_MTM)
		if (m_pModule->m_PlayerEmulation == EMULATION_PT)
			m_Tracks[i] = new CProTrackerTrack;
#endif

#ifdef MODULE_S3M
		if (m_pModule->m_PlayerEmulation == EMULATION_ST3)
			m_Tracks[i] = new CScreamTracker3Track;
#endif

#if defined(MODULE_MOD) || defined(MODULE_XM)
		if (m_pModule->m_PlayerEmulation == EMULATION_FT2)
			m_Tracks[i] = new CFastTracker2Track;
#endif

		Assert(m_Tracks[i]);

		m_Tracks[i]->Initialize(m_pModule, this, &m_pMixerVoices->GetVoice(i));
	}
}

// ----------------------------------------------------------------
// Name:		ReleaseTracks
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::ReleaseTracks()
{
	for (int i = 0; i < MAX_TRACKS; i++)
		SafeDelete(m_Tracks[i]);
}

// ----------------------------------------------------------------
// Name:		AllocateInternalChannels
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::AllocateInternalChannels()
{
	ReleaseInternalChannels();

	m_pMixerVoices = CAudioKit::GetInstance().AllocateVoices(m_NumTracks);
}

// ----------------------------------------------------------------
// Name:		ReleaseInternalChannels
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::ReleaseInternalChannels()
{
	if (CAudioKit::IsCreated() && m_pMixerVoices)
	{
		CAudioKit::GetInstance().ReleaseVoices(m_pMixerVoices);
		m_pMixerVoices = 0x0;
	}
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::Start(CModule &rModule, bool Looped)
{
	Stop();

	m_pModule = &rModule;
	m_Looped = Looped;

	if (IsReady())
	{
		m_BPM = m_pModule->m_InitialBPM;
		m_Speed = m_pModule->m_InitialSpeed;
		m_NumTracks = m_pModule->GetNumTracks();
		m_GlobalVolume = 64;
		m_MasterVolume = 64;

		m_Tick = 0;
		m_CurrentRow = 0;
		m_CurrentPattern = m_pModule->m_PatternOrders[0];
		m_SongPosition = 0;
		m_PatternDelay = 0;

		AllocateInternalChannels();
		AllocateTracks();

		for (int i = 0; i < m_NumTracks; i++)
		{
			// Reset tracks
			m_Tracks[i]->Reset();

			// Load default pan positions
			m_Tracks[i]->SetPan(m_pModule->m_InitialPan[i]);
		}

		m_Playing = true;

		CAudioKit::GetInstance().AttachModule(this);
	}
}

// ----------------------------------------------------------------
// Name:		Stop
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::Stop()
{
	m_Playing = false;
	
	if (m_pMixerVoices)
	{
		CAudioKit::GetInstance().AttachModule(0x0);

		for (int i = 0; i < m_NumTracks; i++)
			m_Tracks[i]->StopSample();

		ReleaseInternalChannels();
	}
}

// ----------------------------------------------------------------
// Name:		TooglePause
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::TooglePause()
{
	if (IsReady())
		m_Playing = !m_Playing;
}

// ----------------------------------------------------------------
// Name:		JumpToNextPattern
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::JumpToNextPattern()
{
	// End of song?
	int LastPosition = m_pModule->m_NumOrders;

	if (++m_SongPosition >= LastPosition)
	{
		m_SongPosition = m_pModule->m_RestartPosition;

		if (!m_Looped)
			Stop();
	}

	m_CurrentPattern = m_pModule->m_PatternOrders[m_SongPosition];
	m_CurrentRow = 0;

	if (m_CurrentPattern >= m_pModule->m_NumPatterns)
		Stop();

	for (int i = 0; i < m_NumTracks; i++)
		m_Tracks[i]->ResetPatternRepeat();
}

// ----------------------------------------------------------------
// Name:		PlayTick
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::PlayTick()
{
	if (m_Playing)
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

// ----------------------------------------------------------------
// Name:		ProcessRow
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::ProcessRow()
{
	m_PatternEffect = -1;

	// End of pattern?
	if (m_CurrentRow >= m_pModule->m_pPatterns[m_CurrentPattern].m_Length)
		JumpToNextPattern();

	if (!m_Playing)
		return;

	// Process each channel/track
	int CurrentNote = m_CurrentRow * m_NumTracks;

	for (int i = 0; i < m_NumTracks; i++)
	{
		const CModule::CNote &Note = m_pModule->m_pPatterns[m_CurrentPattern].GetNote(CurrentNote++);
		m_Tracks[i]->HandleNote(Note);
	}

	for (int i = 0; i < m_NumTracks; i++)
		m_Tracks[i]->ApplyMixerChanges();

	// Step
	m_CurrentRow++;

	// Pattern Effects
	switch (m_PatternEffect)
	{
		case -1:
			break;

		case PATTERNEFFECT_JUMP:
			if (m_PatternEffectParam < m_pModule->m_NumOrders)
			{
				m_CurrentRow = 0;
				m_SongPosition = m_PatternEffectParam;
				m_CurrentPattern = m_pModule->m_PatternOrders[m_SongPosition];
			}
			break;

		case PATTERNEFFECT_BREAK:
			if (IsLastPattern())
			{
				m_SongPosition = 0;
				m_CurrentPattern = m_pModule->m_PatternOrders[0];
			}
			else
				JumpToNextPattern();

			m_CurrentRow = m_PatternEffectParam;
			break;

		case PATTERNEFFECT_LOOP:
			m_CurrentRow = m_PatternEffectParam;
			break;
	}
}

// ----------------------------------------------------------------
// Name:		ProcessEffects
// Description: None
// ----------------------------------------------------------------
void CModulePlayer::ProcessEffects()
{
	for (int i = 0; i < m_NumTracks; i++)
		m_Tracks[i]->UpdateEffects(m_Tick);

	for (int i = 0; i < m_NumTracks; i++)
		m_Tracks[i]->ApplyMixerChanges();
}


// ----------------------------------------------------------------
// Name:		IsLastPattern
// Description: None
// ----------------------------------------------------------------
bool CModulePlayer::IsLastPattern() const
{
	return m_SongPosition == m_pModule->m_NumOrders - 1;
}
