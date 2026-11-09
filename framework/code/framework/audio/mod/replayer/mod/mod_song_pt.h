// ----------------------------------------------------------------
// File: mod_song_pt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleSong_PT
// Description:	ProTracker .mod
// ----------------------------------------------------------------
class FModuleSong_PT final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	FModuleSong_PT() : FModuleSong(FModuleTracker::PROTRACKER) { }
	~FModuleSong_PT() = default;

	// Returns true if the song has a FModuleChannel_PT::FLAG_* flag
	bool HasFlag(int Flag) const { return (m_Flags & Flag) != 0; }

private:
	uint16 m_Flags = 0;		// FModuleChannel_PT::FLAG_*
};
