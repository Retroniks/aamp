// ----------------------------------------------------------------
// File: mod_sequencer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_replayer.h"
#include "mod_channel.h"
#include "mod_sequencer.h"
#include "mod/mod_sequencer_pt.h"
#include "s3m/mod_sequencer_st3.h"
#include "xm/mod_sequencer_ft2.h"
#include "it/mod_sequencer_it.h"
#include "psm/mod_sequencer_psm.h"
#include "psm/mod_sequencer_psm16.h"
#include "stm/mod_sequencer_st2.h"

// ----------------------------------------------------------------
// Function:	FModuleSequencer
// Description:	N/A
// ----------------------------------------------------------------
FModuleSequencer::FModuleSequencer(const FModuleSong* pSong, FModuleState* pState)
{
	m_pSong = pSong;
	m_pState = pState;
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FModuleSequencer> FModuleSequencer::Create(const FModuleSong* pSong, FModuleState* pState)
{
	if (pSong->IsTracker(FModuleSong::TRACKER_ST3))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_ST3(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_FT2))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_FT2(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_IT))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_IT(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_PSM))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_PSM(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_PSM16))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_PSM16(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_ST2))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_ST2(pSong, pState));

	F_ASSERT(pSong->IsTracker(FModuleSong::TRACKER_PT));
	return FUniquePtr<FModuleSequencer>(new FModuleSequencer_PT(pSong, pState));
}

// ----------------------------------------------------------------
// Function:	CollectVirtualChannels
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels)
{
	for (FModuleChannel* pChannel : Channels)
		rVirtualChannels.PushBack(pChannel);
}

// ----------------------------------------------------------------
// Function:	SetStartOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer::SetStartOrder(int iOrder)
{
	return m_pState->SetOrder(iOrder, 0);
}

// ----------------------------------------------------------------
// Function:	ResetRow
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer::ResetRow()
{
	bool bMoved = false;

	if (m_bPatternBreak)
		bMoved = ApplyPatternBreak(m_PatternBreakRow);

	if (m_PatternRepeatPos >= 0)
	{
		m_pState->SetRow(m_PatternRepeatPos);
		bMoved = true;
	}

	ClearPatternJumps();

	return bMoved;
}

// ----------------------------------------------------------------
// Function:	StepPatternDelay
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer::StepPatternDelay()
{
	if (m_PatternDelay <= 0)
		return false;

	ResetPatternDelayRow();
	m_PatternDelay--;

	return true;
}

// ----------------------------------------------------------------
// Function:	SetNextOrder
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer::SetNextOrder()
{
	return m_pState->SetNextOrder(0);
}

// ----------------------------------------------------------------
// Function:	SetGlobalVolume
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::SetGlobalVolume(int GlobalVolume)
{
	if (m_pState->SetGlobalVolume(GlobalVolume))
		m_pState->FlagGlobalMixerChange(F_MOD_MIXERCHANGE_VOLUME);
}

// ----------------------------------------------------------------
// Function:	SetPatternJump
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::SetPatternJump(int iOrder)
{
	SetPatternJumpOrder(iOrder);
	m_PatternBreakRow = 0;
}

// ----------------------------------------------------------------
// Function:	SetPatternBreak
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::SetPatternBreak(int Row)
{
	m_bPatternBreak = true;
	m_PatternBreakRow = Row;
}

// ----------------------------------------------------------------
// Function:	SetPatternRepeatPos
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::SetPatternRepeatPos(int Row)
{
	m_PatternRepeatPos = Row;
}

// ----------------------------------------------------------------
// Function:	SetPatternDelay
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::SetPatternDelay(int Delay)
{
	m_PatternDelay = Delay;
}

// ----------------------------------------------------------------
// Function:	SetPatternJumpOrder
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::SetPatternJumpOrder(int iOrder)
{
	if (iOrder >= m_pSong->GetNumOrders())
		iOrder = 0; // TODO: Verify this

	m_bPatternBreak = true;
	m_PatternBreakOrder = iOrder;
}

// ----------------------------------------------------------------
// Function:	ApplyPatternBreak
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSequencer::ApplyPatternBreak(int Row)
{
	const int iOrder = m_PatternBreakOrder >= 0 ? m_PatternBreakOrder : m_pState->GetOrder() + 1;

	return m_pState->SetOrder(iOrder, Row);
}

// ----------------------------------------------------------------
// Function:	ClearPatternJumps
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::ClearPatternJumps()
{
	m_bPatternBreak = false;
	m_PatternBreakRow = 0;
	m_PatternRepeatPos = -1;
	m_PatternBreakOrder = -1;
}
