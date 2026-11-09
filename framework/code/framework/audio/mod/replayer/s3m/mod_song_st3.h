// ----------------------------------------------------------------
// File: mod_song_st3.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleSong_ST3
// Description:	Scream Tracker 3 .s3m
// ----------------------------------------------------------------
class FModuleSong_ST3 final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	FModuleSong_ST3() : FModuleSong(FModuleTracker::SCREAM_TRACKER_3) { }
	~FModuleSong_ST3() = default;

	// Returns true if the song has a FModuleChannel_ST3::FLAG_* flag
	bool HasFlag(int Flag) const { return (m_Flags & Flag) != 0; }

private:
	uint16 m_Flags = 0;		// FModuleChannel_ST3::FLAG_*
};
