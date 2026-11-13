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
	if (pSong->IsTracker(FModuleTracker::SCREAM_TRACKER_3))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_ST3(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::FASTTRACKER_2))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_FT2(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::IMPULSE_TRACKER))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_IT(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::MASI))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_PSM(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::MASI_OLD))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_PSM16(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::SCREAM_TRACKER_2))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_ST2(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::MULTI_TRACKER))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_MT(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::COMPOSER_669))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_669(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::POLY_TRACKER))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_Poly(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::DIGITRAKKER))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_DT(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::ULTRA_TRACKER))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_UT(pSong, pState));
	else if (pSong->IsTracker(FModuleTracker::X_TRACKER))
		return FUniquePtr<FModuleSequencer>(new FModuleSequencer_XT(pSong, pState));

	F_ASSERT(pSong->IsTracker(FModuleTracker::PROTRACKER));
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
// Function:	CollectProcessOrder
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSequencer::CollectProcessOrder(int nChannels, FArray<int>& rProcessOrder)
{
	rProcessOrder.SetNum(nChannels);
	for (int i = 0; i < nChannels; i++)
		rProcessOrder[i] = i;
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
