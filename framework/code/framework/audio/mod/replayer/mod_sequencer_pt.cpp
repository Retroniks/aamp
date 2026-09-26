// ----------------------------------------------------------------
// File: mod_sequencer_pt.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "mod_sequencer_pt.h"
#include "mod_channel_pt.h"

// ----------------------------------------------------------------
// Function:	FModuleSequencer_PT
// Description:	N/A
// ----------------------------------------------------------------
FModuleSequencer_PT::FModuleSequencer_PT(const FModuleSong* pSong, FModuleState* pState)
	: FModuleSequencer(pSong, pState)
{
}

// ----------------------------------------------------------------
// Function:	CreateChannel
// Description:	N/A
// ----------------------------------------------------------------
FModuleChannel* FModuleSequencer_PT::CreateChannel()
{
	return new FModuleChannel_PT(this);
}
