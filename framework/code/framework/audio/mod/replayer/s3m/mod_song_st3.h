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
	// Returns the S3M channel setting of a channel
	int GetChannelSetting(int i) const { return m_aChannelSetting[i]; }

private:
	uint16 m_Flags = 0;									// FModuleChannel_ST3::FLAG_*
	uint8 m_aChannelSetting[F_MOD_MAX_CHANNELS] = {};	// S3M channel setting of each channel (0 - 24)
};
