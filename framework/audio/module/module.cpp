// ----------------------------------------------------------------
// File: module.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiokit.h>
#include <framework/audio/mixer/mixer.h>
#include "module.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::CModule()
{
	m_Looped		= false;
	m_pMixerVoices	= 0x0;

	Clear();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CModule::~CModule()
{
	m_Channels.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CModule::Clear()
{
	StopPlayer();

	m_Ready				= false;
	m_Playing			= false;
	m_MasterVolume		= 64;
	m_RestartPosition	= 0;
	m_Flags				= 0;
	m_FormatFlags		= 0;

	m_Patterns.Clear();
	m_PatternOrders.Clear();
	m_Instruments.Clear();
	m_Channels.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		AllocateInternalChannels
// Description: None
// ----------------------------------------------------------------
void CModule::AllocateInternalChannels()
{
	ReleaseInternalChannels();

	m_pMixerVoices = CAudioKit::GetInstance().AllocateVoices(m_Channels.GetLength());

	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i]->Initialize(this, &m_pMixerVoices->GetVoice(i));
}

// ----------------------------------------------------------------
// Name:		ReleaseInternalChannels
// Description: None
// ----------------------------------------------------------------
void CModule::ReleaseInternalChannels()
{
	if (m_pMixerVoices)
	{
		CAudioKit::GetInstance().ReleaseVoices(m_pMixerVoices);
		m_pMixerVoices = 0x0;
	}
}

// ----------------------------------------------------------------
// Name:		PrepareForPlaying
// Description: None
// ----------------------------------------------------------------
void CModule::PrepareForPlaying()
{
	// Prepare samples
	for (int i = 0; i < m_Instruments.GetLength(); i++)
	{
		if (m_Instruments[i].m_Valid)
		{
			for (int j = 0; j < m_Instruments[i].m_Samples.GetLength(); j++)
				m_Instruments[i].m_Samples[j]->Prepare();
		}
		else
			m_Instruments[i].m_Samples.DeleteAndClear();
	}
}

// ----------------------------------------------------------------
// Name:		IsValidNote
// Description: None
// ----------------------------------------------------------------
bool CModule::IsValidNote(int iInst, int Note) const
{
	return IsValidInstrument(iInst) && m_Instruments[iInst].m_Samples.IsValidIndex(m_Instruments[iInst].m_SampleTable[Note]) &&
           m_Instruments[iInst].m_Samples[m_Instruments[iInst].m_SampleTable[Note]]->m_Valid;
}

// ----------------------------------------------------------------
// Name:		IsValidInstrument
// Description: None
// ----------------------------------------------------------------
bool CModule::IsValidInstrument(int iInst) const
{
	return m_Instruments.IsValidIndex(iInst) && m_Instruments[iInst].m_Valid && !m_Instruments[iInst].m_Samples.IsEmpty();
}

// ----------------------------------------------------------------
// Name:		StartPlayer
// Description: None
// ----------------------------------------------------------------
void CModule::StartPlayer()
{
	if (m_Ready && m_PatternOrders.GetLength())
	{
		StopPlayer();
		SetBPM(m_InitialBPM);
		AllocateInternalChannels();

		CAudioKit::GetInstance().AttachModule(this);

		m_Speed = m_InitialSpeed;;
		m_GlobalVolume = 64;

		m_Tick = 0;
		m_CurrentRow = 0;
		m_CurrentPattern = m_PatternOrders[0];
		m_SongPosition = 0;
		m_PatternDelay = 0;

		for (int i = 0; i < m_Channels.GetLength(); i++)
			m_Channels[i]->Reset();

		m_Playing = true;
	}
}

// ----------------------------------------------------------------
// Name:		StopPlayer
// Description: None
// ----------------------------------------------------------------
void CModule::StopPlayer()
{
	m_Playing = false;

	if (m_pMixerVoices)
	{
		CAudioKit::GetInstance().AttachModule(0x0);

		for (int i = 0; i < m_Channels.GetLength(); i++)
			m_Channels[i]->StopSample();

		ReleaseInternalChannels();
	}
}

// ----------------------------------------------------------------
// Name:		TooglePause
// Description: None
// ----------------------------------------------------------------
void CModule::TooglePause()
{
	if (m_Ready)
		m_Playing = !m_Playing;
}

// ----------------------------------------------------------------
// Name:		SetBPM
// Description: None
// ----------------------------------------------------------------
void CModule::SetBPM(int BPM)
{
	m_BPM = BPM;
}

// ----------------------------------------------------------------
// Name:		IsLastPattern
// Description: None
// ----------------------------------------------------------------
bool CModule::IsLastPattern() const
{
	return m_SongPosition == m_PatternOrders.GetLength()-1;
}

// ----------------------------------------------------------------
// Name:		JumpToNextPattern
// Description: None
// ----------------------------------------------------------------
void CModule::JumpToNextPattern()
{
	// End of song?
	if (++m_SongPosition >= m_PatternOrders.GetLength())
	{
		m_SongPosition = m_RestartPosition;

		if (!m_Looped)
			StopPlayer();
	}

	m_CurrentPattern = m_PatternOrders[m_SongPosition];
	m_CurrentRow = 0;

	if (!m_Patterns.IsValidIndex(m_CurrentPattern))
		StopPlayer();

	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i]->ResetPatternRepeat();
}

// ----------------------------------------------------------------
// Name:		PlayTick
// Description: None
// ----------------------------------------------------------------
void CModule::PlayTick()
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
void CModule::ProcessRow()
{
	m_PatternEffect = -1;

	// End of pattern?
	if (m_CurrentRow >= m_Patterns[m_CurrentPattern].m_Length)
		JumpToNextPattern();

	if (!m_Playing)
		return;

	// Process each channel/track
	int CurrentNote = m_CurrentRow * m_Channels.GetLength();

	for (int i = 0; i < m_Channels.GetLength(); i++)
	{
		const CNote &Note = m_Patterns[m_CurrentPattern].GetNote(CurrentNote++);
		m_Channels[i]->HandleNote(Note);
	}

	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i]->ApplyMixerChanges();

	// Step
	m_CurrentRow++;

	// Pattern Effects
	switch (m_PatternEffect)
	{
		case -1:
			break;

		case PATTERNEFFECT_JUMP:
			if (m_PatternEffectParam < m_PatternOrders.GetLength())
			{
				m_CurrentRow = 0;
				m_SongPosition = m_PatternEffectParam;
				m_CurrentPattern = m_PatternOrders[m_SongPosition];
			}
			break;

		case PATTERNEFFECT_BREAK:
			if (IsLastPattern())
			{
				m_SongPosition = 0;
				m_CurrentPattern = m_PatternOrders[0];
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
void CModule::ProcessEffects()
{
	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i]->UpdateEffects(m_Tick);

	for (int i = 0; i < m_Channels.GetLength(); i++)
		m_Channels[i]->ApplyMixerChanges();
}

// ----------------------------------------------------------------
// Name:		AddNote
// Description: None
// ----------------------------------------------------------------
void CModule::CPattern::AddNote(const CNote &Note)
{
	// Don't add empty notes
	if (Note.m_Note == -1 && Note.m_iInstrument == -1 && Note.m_Effect == 0 && Note.m_EffectParam == 0 && Note.m_VolumeColumn == 0)
		return;

	m_Notes.InsertLast(Note);
}

// ----------------------------------------------------------------
// Name:		GetNote
// Description: None
// ----------------------------------------------------------------
const CModule::CNote& CModule::CPattern::GetNote(int Index)
{
	static uint16 CachedIndex; // Cache last note index (the cache will only be wrong when pattern jump happens)
	static CNote EmptyNote;

	// If the caches index is wrong, begin search from 0
	if (!m_Notes.IsValidIndex(CachedIndex) || m_Notes[CachedIndex].m_Index > Index)
		CachedIndex = 0;

	// Search for this note
	for (int i = CachedIndex; i < m_Notes.GetLength(); i++)
	{
		if (m_Notes[i].m_Index == Index)
		{
			// Found note
			CachedIndex = i;
			return m_Notes[i];
		}
		else if (m_Notes[i].m_Index > Index)
		{
			// Empty note found
			CachedIndex = i;
			return EmptyNote;
		}
	}

	return EmptyNote;
}
