// ----------------------------------------------------------------
// File: mod_sequencer_pt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>

// ----------------------------------------------------------------
// Class:		FModuleSequencer_PT
// Description:	Pro Tracker song flow
// ----------------------------------------------------------------
class FModuleSequencer_PT : public FModuleSequencer
{
public:
	FModuleSequencer_PT(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_PT() = default;

	// Creates a Pro Tracker channel
	virtual FModuleChannel* CreateChannel() override;
};
