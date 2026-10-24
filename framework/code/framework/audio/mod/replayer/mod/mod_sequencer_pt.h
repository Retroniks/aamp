// ----------------------------------------------------------------
// File: mod_sequencer_pt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_pt.h"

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
	// Returns the song
	const FModuleSong_PT* GetSong() const { return static_cast<const FModuleSong_PT*>(FModuleSequencer::GetSong()); }
};
