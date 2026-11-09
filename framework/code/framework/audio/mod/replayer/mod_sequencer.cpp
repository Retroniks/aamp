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
#include "mtm/mod_sequencer_mt.h"
#include "669/mod_sequencer_669.h"
#include "ptm/mod_sequencer_poly.h"
#include "mdl/mod_sequencer_dt.h"
#include "ult/mod_sequencer_ut.h"
#include "dmf/mod_sequencer_xt.h"

// ----------------------------------------------------------------
// Function:	FModuleSequencer
// Description:	N/A
// ----------------------------------------------------------------
FModuleSequencer::FModuleSequencer(FModuleState* pState)
{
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
	else if (pSong->IsTracker(FModuleSong::TRACKER_MT))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_MT(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_669))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_669(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_POLY))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_Poly(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_DT))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_DT(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_UT))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_UT(pSong, pState));
	else if (pSong->IsTracker(FModuleSong::TRACKER_XT))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_XT(pSong, pState));

	F_ASSERT(pSong->IsTracker(FModuleSong::TRACKER_PT));
	return FUniquePtr<FModuleSequencer>(new FModuleSequencer_PT(pSong, pState));
}

// ----------------------------------------------------------------
// Function:	CollectVirtualChannels
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels)
{
	rVirtualChannels.SetNum(Channels.GetNum());
	for (int i = 0; i < Channels.GetNum(); i++)
		rVirtualChannels[i] = Channels[i];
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
