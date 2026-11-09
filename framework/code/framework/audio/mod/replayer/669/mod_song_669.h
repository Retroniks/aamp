// ----------------------------------------------------------------
// File: mod_song_669.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleSong_669
// Description:	Composer 669 .669
// ----------------------------------------------------------------
class FModuleSong_669 final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	static constexpr int MAX_SAMPLES	= 64;
	static constexpr int MAX_PATTERNS	= 128;
	static constexpr int NUM_CHANNELS	= 8;
	static constexpr int NUM_ROWS		= 64;

public:
	FModuleSong_669() : FModuleSong(FModuleTracker::COMPOSER_669) { }
	~FModuleSong_669() = default;

	// Returns the tempo of a pattern, its ticks per row with 0 for 256
	uint8 GetPatternTempo(int iPattern) const { return m_aPatternTempos[iPattern]; }

private:
	uint8 m_aPatternTempos[MAX_PATTERNS] = {};		// Tempo by pattern
};
