// ----------------------------------------------------------------
// File: mod_replayer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>
#include "mod_screamtracker3.h"
#include "mod_fasttracker2.h"
#include "mod_protracker.h"
#include "mod_replayer.h"
#include "mod_track.h"

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::Reset(const FMODSong* pSong, int Flags)
{
	m_Row = 0;
	m_PlayingRow = m_Row;
	m_Tick = 0;
	m_iOrder = 0;
	m_iPattern = 0;
	m_GlobalVolume = 64;
	m_PatternDelay = 0;
	m_bPatternBreak = false;
	m_PatternBreakRow = 0;
	m_PatternBreakOrder = -1;
	m_PatternRepeatPos = -1;
	m_PendingMixerChanges = 0;
	m_FT2_LastPatternRepeatPos = 0;
	m_Flags = Flags;

	m_BPM = pSong->GetInitialBPM();
	m_Speed = pSong->GetInitialSpeed();
	m_pSong = pSong;
}

// ----------------------------------------------------------------
// Function:	TickPre
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::TickPre()
{
	m_bPatternBreak = false;
	m_PatternRepeatPos = -1;
	m_PatternBreakOrder = -1;
	m_PatternBreakRow = 0;
	m_PendingMixerChanges = 0;

	m_Events.Clear();
}

// ----------------------------------------------------------------
// Function:	TickPost
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::TickPost()
{
	if (++m_Tick >= m_Speed)
		m_Tick = 0;
}

// ----------------------------------------------------------------
// Function:	AddEvent
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::AddEvent(FModuleEvent::LType Type, uint8 iChannel, int32 Parameter0, int32 Parameter1)
{
	FModuleEvent Command;
	Command.m_Type = Type;
	Command.m_iChannel = iChannel;
	Command.m_Parameter0 = Parameter0;
	Command.m_Parameter1 = Parameter1;
	m_Events.PushBack(Command);
}

// ----------------------------------------------------------------
// Function:	SetGlobalVolume
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::SetGlobalVolume(int GlobalVolume)
{
	GlobalVolume = FClamp(GlobalVolume, 0, 64);
	if (GlobalVolume != m_GlobalVolume)
	{
		m_GlobalVolume = GlobalVolume;
		m_PendingMixerChanges |= MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPatternJump
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::SetPatternJump(int iOrder)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = 0; // TODO: Verify this

	if (iOrder <= m_iOrder && m_Flags & MOD_FLOWFLAG_NOJUMPBACK)
		return;

	m_bPatternBreak = true;
	m_PatternBreakOrder = iOrder;

	// ST3: No row reset
	if (m_pSong->GetEmulation() != MOD_EMULATION_ST3)
		m_PatternBreakRow = 0;
}

// ----------------------------------------------------------------
// Function:	SetPatternBreak
// Description: N/A
// ----------------------------------------------------------------
void FMODFlow::SetPatternBreak(int Row)
{
	m_bPatternBreak = true;
	m_PatternBreakRow = Row;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FMODReplayer
// Description: N/A
// ----------------------------------------------------------------
FMODReplayer::FMODReplayer(FAudioDriver* pAudioDriver)
{
	m_bPlaying = false;
	m_nTracks = 0;
	m_pSong = nullptr;
	m_pMixer = nullptr;
	m_pAudioDriver = pAudioDriver;

	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		m_Tracks[i] = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FMODReplayer
// Description: N/A
// ----------------------------------------------------------------
FMODReplayer::~FMODReplayer()
{
	PlaybackStop();
	ReleaseTracks();
	ReleaseInternalChannels();
}

// ----------------------------------------------------------------
// Function:	AllocateTracks
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::AllocateTracks()
{
	for (int i = 0; i < m_nTracks; i++)
	{
		F_ASSERT(m_Tracks[i] == nullptr);

#if defined MODULE_MOD || defined MODULE_MTM
		if (m_pSong->m_Emulation == MOD_EMULATION_PT)
			m_Tracks[i] = new FMODTrack_ProTracker;
#endif

#ifdef MODULE_S3M
		if (m_pSong->m_Emulation == MOD_EMULATION_ST3)
			m_Tracks[i] = new FMODTrack_ScreamTracker3;
#endif

#if defined MODULE_MOD || defined MODULE_XM
		if (m_pSong->m_Emulation == MOD_EMULATION_FT2)
			m_Tracks[i] = new FMODTrack_FastTracker2;
#endif

		F_ASSERT(m_Tracks[i] != nullptr);
	}
}

// ----------------------------------------------------------------
// Function:	ReleaseTracks
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::ReleaseTracks()
{
	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		F_SAFEDELETE(m_Tracks[i]);

	m_nTracks = 0;
}

// ----------------------------------------------------------------
// Function:	AllocateInternalChannels
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::AllocateInternalChannels()
{
	F_ASSERT(m_pMixer == nullptr);
	m_pMixer = m_pAudioDriver->CreateVoicePool(m_nTracks);
}

// ----------------------------------------------------------------
// Function:	ReleaseInternalChannels
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::ReleaseInternalChannels()
{
	if (m_pMixer)
	{
		m_pAudioDriver->DestroyVoicePool(m_pMixer);
		m_pMixer = nullptr;
	}
}

// ----------------------------------------------------------------
// Function:	PlaybackStart
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::PlaybackStart(const FMODSong* pSong, int FlowFlags)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	PlaybackStop();
	ReleaseTracks();
	ReleaseInternalChannels();

	m_pSong = pSong;

	if (IsReady())
	{
		m_Flow.Reset(m_pSong, FlowFlags);

		m_nTracks = m_pSong->GetNumTracks();
		m_MasterVolume = 64;

		// Play from beginning
		OrderJump(0, 0);

		AllocateTracks();
		AllocateInternalChannels();

		for (int i = 0; i < m_nTracks; i++)
			m_Tracks[i]->Initialize(m_pSong, m_pMixer->GetVoice(i), i, m_pSong->m_InitialPan[i]);

		m_bPlaying = true;
		m_pAudioDriver->SetMusic(this);
	}
}

// ----------------------------------------------------------------
// Function:	PlaybackStop
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::PlaybackStop()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	m_pSong = nullptr;
	m_bPlaying = false;

	if (m_pMixer)
	{
		m_pAudioDriver->SetMusic(nullptr);

		for (int i = 0; i < m_nTracks; i++)
			m_Tracks[i]->StopVoice();

		ReleaseTracks();
		ReleaseInternalChannels();
	}
}

// ----------------------------------------------------------------
// Function:	PlaybackPause
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::PlaybackPause()
{
	if (IsReady())
	{
		m_bPlaying = !m_bPlaying;
	}
}

// ----------------------------------------------------------------
// Function:	OrderJump
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::OrderJump(int iOrder, int Row)
{
	if (iOrder >= m_pSong->m_nOrders)
	{
		iOrder = m_pSong->m_iRestartPosition;

		if (!(m_Flow.GetFlags() & MOD_FLOWFLAG_LOOP))
		{
			PlaybackStop();
			return;
		}
	}

	F_ASSERT(iOrder < m_pSong->m_nOrders);

	int iPattern = m_pSong->m_PatternOrders[iOrder];

	m_Flow.SetRow(Row);
	m_Flow.SetOrder(iOrder);
	m_Flow.SetPattern(iPattern);

	if (iPattern >= m_pSong->m_nPatterns)
		PlaybackStop();
}

// ----------------------------------------------------------------
// Function:	OrderJumpNext
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::OrderJumpNext()
{
	int StartingRow = 0;

	// FT2: Starting row is affected by the last pattern repeat
	if (m_pSong->m_Emulation == MOD_EMULATION_FT2)
	{
		StartingRow = m_Flow.m_FT2_LastPatternRepeatPos;
		m_Flow.m_FT2_LastPatternRepeatPos = 0;
	}

	OrderJump(m_Flow.GetOrder() + 1, StartingRow);
}

// ----------------------------------------------------------------
// Function:	Tick
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::Tick()
{
	if (m_bPlaying)
	{
		F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

		// Pre-tick
		m_Flow.TickPre();

		int Tick = m_Flow.GetTick();
		if (Tick == 0)
		{
			if (m_Flow.m_PatternDelay > 0)
			{
				m_Flow.m_PatternDelay--;
				ProcessEffects();
			}
			else
				ProcessRow();
		}
		else
			ProcessEffects();

		// Update mixer
		for (int i = 0; i < m_nTracks; i++)
		{
			m_Tracks[i]->FlagMixerChange(m_Flow.m_PendingMixerChanges);
			m_Tracks[i]->ApplyMixerChanges(&m_Flow, m_MasterVolume);
		}

		// Post-tick
		m_Flow.TickPost();
	}
}

// ----------------------------------------------------------------
// Function:	ProcessRow
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::ProcessRow()
{
	// End of pattern?
	if (m_Flow.m_Row >= m_pSong->m_pPatterns[m_Flow.m_iPattern].m_Length)
		OrderJumpNext();

	if (!m_bPlaying)
		return;

	// Process each channel/track
	int CurrentNote = m_Flow.m_Row * m_nTracks;

	for (int i = 0; i < m_nTracks; i++)
	{
		const FMODSong::LNote& Note = m_pSong->m_pPatterns[m_Flow.m_iPattern].GetNote(CurrentNote++);
		m_Tracks[i]->OnProcessRow(&m_Flow, Note);
	}

	// Step
	m_Flow.m_PlayingRow = m_Flow.m_Row++;

	// Pattern break
	{
		bool bPatternBreak = m_Flow.m_bPatternBreak;

		// ST3: Only do pattern break if repeat pos is not set
		if (m_pSong->m_Emulation == MOD_EMULATION_ST3)
			bPatternBreak &= m_Flow.m_PatternRepeatPos < 0;

		if (bPatternBreak)
		{
			const int iOrder = (m_Flow.m_PatternBreakOrder >= 0) ? m_Flow.m_PatternBreakOrder : (m_Flow.m_iOrder + 1);
			OrderJump(iOrder, m_Flow.m_PatternBreakRow);
		}
	}

	// Pattern repeat
	if (m_Flow.m_PatternRepeatPos >= 0)
	{
		m_Flow.m_Row = m_Flow.m_PatternRepeatPos;
		m_Flow.m_FT2_LastPatternRepeatPos= m_Flow.m_PatternRepeatPos;
	}
}

// ----------------------------------------------------------------
// Function:	ProcessEffects
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::ProcessEffects()
{
	for (int i = 0; i < m_nTracks; i++)
		m_Tracks[i]->OnProcessEffects(&m_Flow);
}

// ----------------------------------------------------------------
// Function:	SetMasterVolume
// Description: N/A
// ----------------------------------------------------------------
void FMODReplayer::SetMasterVolume(uint8 Volume)
{
	if (Volume != m_MasterVolume)
	{
		m_MasterVolume = Volume;

		for (int i = 0; i < m_nTracks; i++)
			m_Tracks[i]->FlagMixerChange(MOD_MIXERCHANGE_VOLUME);
	}
}
