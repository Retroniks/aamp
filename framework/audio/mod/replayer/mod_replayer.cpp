// ----------------------------------------------------------------
// File: mod_replayer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include "mod_replayer.h"
#include "mod_channel_pt.h"
#include "mod_channel_st3.h"
#include "mod_channel_ft2.h"

// ----------------------------------------------------------------
// Function:	FModuleEvent
// Description: N/A
// ----------------------------------------------------------------
FModuleEvent::FModuleEvent(LType Type, uint8 iChannel, int32 Parameter0, int32 Parameter1)
	: m_Type(Type)
	, m_iChannel(iChannel)
	, m_Parameter0(Parameter0)
	, m_Parameter1(Parameter1)
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FModuleFlowState
// Description: N/A
// ----------------------------------------------------------------
FModuleFlowState::FModuleFlowState()
{
	FMemory::Zero(*this);
}

// ----------------------------------------------------------------
// Function:	ResetSong
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::ResetSong(const FModuleSong* pSong)
{
	m_pSong = pSong;
	m_Tempo = pSong->GetInitialTempo();
	m_Speed = pSong->GetInitialSpeed();

	m_Tick = 0;
	m_Row = 0;
	m_LastRow = m_Row;
	m_iOrder = 0;
	m_iPattern = 0;

	m_GlobalVolume = 64;
	m_GlobalMixerChanges = 0;

	m_PatternDelay = 0;
	m_PatternBreakRow = 0;
	m_PatternBreakOrder = -1;
	m_PatternRepeatPos = -1;
	m_FT2_LastPatternRepeatPos = 0;
	m_bPatternBreak = false;

	m_bResetPattern = true;

	m_PlayedOrders.Clear();
}

// ----------------------------------------------------------------
// Function:	ResetRow
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::ResetRow()
{
	// Pattern break
	{
		bool bPatternBreak = m_bPatternBreak;

		// ST3: Only do pattern break if repeat pos is not set
		if (m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
			bPatternBreak &= m_PatternRepeatPos < 0;

		if (bPatternBreak)
		{
			const int iOrder = (m_PatternBreakOrder >= 0) ? m_PatternBreakOrder : (m_iOrder + 1);
			SetOrder(iOrder, m_PatternBreakRow);
		}
	}

	// Pattern repeat
	if (m_PatternRepeatPos >= 0)
	{
		m_Row = m_PatternRepeatPos;
		m_FT2_LastPatternRepeatPos = m_PatternRepeatPos;
	}

	m_bPatternBreak = false;
	m_PatternBreakRow = 0;
	m_PatternRepeatPos = -1;
	m_PatternBreakOrder = -1;
}

// ----------------------------------------------------------------
// Function:	ResetTick
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::ResetTick()
{
	m_GlobalMixerChanges = 0;
}

// ----------------------------------------------------------------
// Function:	StepTick
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::StepTick()
{
	m_LastTick = m_Tick;

	if (++m_Tick >= m_Speed)
		m_Tick = 0;
}

// ----------------------------------------------------------------
// Function:	SetOrder
// Description: N/A
// ----------------------------------------------------------------
bool FModuleFlowState::SetOrder(int iOrder, int Row)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = m_pSong->GetRestartPosition();

	if (m_LoopMode == FModuleLoopMode::NEVER && m_PlayedOrders.GetBit(iOrder))
		return false;

	m_PlayedOrders.SetBit(iOrder, true);

	const int iPattern = m_pSong->GetOrder(iOrder);
	if (m_pSong->IsValidPattern(iPattern))
	{
		m_Row = Row;
		m_iOrder = iOrder;
		m_iPattern = iPattern;
		m_bResetPattern = true;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetNextOrder
// Description: N/A
// ----------------------------------------------------------------
bool FModuleFlowState::SetNextOrder()
{
	int StartingRow = 0;

	// FT2: Starting row is affected by the last pattern repeat
	if (m_pSong->IsTracker(FModuleSong::TRACKER_FT2))
	{
		StartingRow = m_FT2_LastPatternRepeatPos;
		m_FT2_LastPatternRepeatPos = 0;
	}

	const bool bLastOrder = m_iOrder == m_pSong->GetNumOrders() - 1;
	if (bLastOrder && m_LoopMode != FModuleLoopMode::ALWAYS)
		return false;

	return SetOrder(m_iOrder + 1, StartingRow);
}

// ----------------------------------------------------------------
// Function:	SetGlobalVolume
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::SetGlobalVolume(int GlobalVolume)
{
	GlobalVolume = FClamp(GlobalVolume, 0, 64);
	if (GlobalVolume != m_GlobalVolume)
	{
		m_GlobalVolume = GlobalVolume;

		// Global volume is deferred in ST3
		if (!m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
			m_GlobalMixerChanges |= F_MOD_MIXERCHANGE_VOLUME;
	}
}

// ----------------------------------------------------------------
// Function:	SetPatternJump
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::SetPatternJump(int iOrder)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = 0; // TODO: Verify this

	if (m_LoopMode == FModuleLoopMode::NEVER && m_PlayedOrders.GetBit(iOrder))
		return;

	m_bPatternBreak = true;
	m_PatternBreakOrder = iOrder;

	// ST3: No row reset
	if (!m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
		m_PatternBreakRow = 0;
}

// ----------------------------------------------------------------
// Function:	SetPatternBreak
// Description: N/A
// ----------------------------------------------------------------
void FModuleFlowState::SetPatternBreak(int Row)
{
	m_bPatternBreak = true;
	m_PatternBreakRow = Row;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FModuleReplayer
// Description: N/A
// ----------------------------------------------------------------
FModuleReplayer::FModuleReplayer()
{
	m_pSong = nullptr;
	m_bEndOfSong = false;
	m_CachedNoteIndex = 0;
}

// ----------------------------------------------------------------
// Function:	~FModuleReplayer
// Description: N/A
// ----------------------------------------------------------------
FModuleReplayer::~FModuleReplayer()
{
	FreeChannels();
}

// ----------------------------------------------------------------
// Function:	AllocateChannels
// Description: N/A
// ----------------------------------------------------------------
void FModuleReplayer::AllocateChannels()
{
	m_Channels.SetNum(m_pSong->GetNumChannels());

	for (int i = 0; i < m_Channels.GetNum(); i++)
	{
		FModuleChannel*& rChannel = m_Channels[i];
		F_ASSERT(rChannel == nullptr);

		if (m_pSong->IsTracker(FModuleSong::TRACKER_PT))
			rChannel = new FModuleChannel_PT;
		else if (m_pSong->IsTracker(FModuleSong::TRACKER_ST3))
			rChannel = new FModuleChannel_ST3;
		else if (m_pSong->IsTracker(FModuleSong::TRACKER_FT2))
			rChannel = new FModuleChannel_FT2;

		F_ASSERT(rChannel != nullptr);

		rChannel->Initialize(m_pSong, i);
		rChannel->SetPanning(m_pSong->GetInitialPanning(i));
	}
}

// ----------------------------------------------------------------
// Function:	FreeChannels
// Description: N/A
// ----------------------------------------------------------------
void FModuleReplayer::FreeChannels()
{
	for (int i = 0; i < m_Channels.GetNum(); i++)
		delete m_Channels[i];

	m_Channels.Clear();
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool FModuleReplayer::Load(const FModuleSong* pSong)
{
	FreeChannels();

	if (pSong->IsLoaded())
	{
		m_FlowState.ResetSong(pSong);
		m_pSong = pSong;
		m_bEndOfSong = false;

		SetOrder(0, 0);
		AllocateChannels();

		return true;
	}

	m_pSong = nullptr;
	m_bEndOfSong = true;

	return false;
}

// ----------------------------------------------------------------
// Function:	RenderFrame
// Description: N/A
// ----------------------------------------------------------------
bool FModuleReplayer::RenderFrame(FModuleFrame& rFrame)
{
	if (!m_bEndOfSong)
	{
		rFrame.m_Events.Clear();

		// Reset for every tick
		m_FlowState.ResetTick();

		// Process
		if (m_FlowState.GetTick() == 0)
		{
			if (m_FlowState.m_PatternDelay > 0)
			{
				m_FlowState.m_PatternDelay--;
				ProcessEffects();
			}
			else
				ProcessRow();
		}
		else
			ProcessEffects();

		// Update mixer
		for (FModuleChannel* pChannel : m_Channels)
		{
			pChannel->FlagMixerChange(m_FlowState.m_GlobalMixerChanges);
			pChannel->ApplyMixerChanges(&m_FlowState, rFrame);
		}

		// Step next tick
		m_FlowState.StepTick();

		// Copy flow state
		rFrame.m_FlowState = m_FlowState;
	}

	return !m_bEndOfSong;
}

// ----------------------------------------------------------------
// Function:	ProcessRow
// Description: N/A
// ----------------------------------------------------------------
void FModuleReplayer::ProcessRow()
{
	m_FlowState.ResetRow();

	// End of pattern?
	if (m_FlowState.m_Row >= m_pSong->GetPattern(m_FlowState.m_iPattern).GetNumRows())
	{
		if (!SetNextOrder())
			return;
	}

	// Reset on new pattern
	if (m_FlowState.CheckResetPattern())
	{
		for (FModuleChannel* pChannel : m_Channels)
			pChannel->ResetPattern(&m_FlowState);
	}

	// Process each channel
	{
		const FModulePattern& Pattern = m_pSong->GetPattern(m_FlowState.m_iPattern);
		int NodeIndex = m_FlowState.m_Row * m_Channels.GetNum();

		for (FModuleChannel* pChannel : m_Channels)
		{
			const FModuleNote& Note = Pattern.GetNote(NodeIndex++, m_CachedNoteIndex);
			pChannel->ProcessRow(&m_FlowState, Note);
		}
	}

	// Step row
	m_FlowState.m_LastRow = m_FlowState.m_Row++;
}

// ----------------------------------------------------------------
// Function:	ProcessEffects
// Description: N/A
// ----------------------------------------------------------------
void FModuleReplayer::ProcessEffects()
{
	for (FModuleChannel* pChannel : m_Channels)
		pChannel->ProcessEffects(&m_FlowState);
}

// ----------------------------------------------------------------
// Function:	SetOrder
// Description: N/A
// ----------------------------------------------------------------
bool FModuleReplayer::SetOrder(int iOrder, int Row)
{
	if (!m_FlowState.SetOrder(iOrder, Row))
	{
		m_bEndOfSong = true;
		return false;
	}

	//for (FModuleChannel* pChannel : m_Channels)
	//	pChannel->ResetPattern(&m_FlowState);

	return true;
}

// ----------------------------------------------------------------
// Function:	SetNextOrder
// Description: N/A
// ----------------------------------------------------------------
bool FModuleReplayer::SetNextOrder()
{
	if (!m_FlowState.SetNextOrder())
	{
		m_bEndOfSong = true;
		return false;
	}

	//for (FModuleChannel* pChannel : m_Channels)
	//	pChannel->ResetPattern(&m_FlowState);

	return true;
}
