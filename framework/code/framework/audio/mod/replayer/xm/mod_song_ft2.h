// ----------------------------------------------------------------
// File: mod_song_ft2.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleInstrument_FT2
// Description:	N/A
// ----------------------------------------------------------------
class FModuleInstrument_FT2 : public FModuleInstrument
{
public:
	FModuleVibrato m_Vibrato;	// Auto vibrato
};

// ----------------------------------------------------------------
// Class:		FModuleSong_FT2
// Description:	Fast Tracker II .xm
// ----------------------------------------------------------------
class FModuleSong_FT2 final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	FModuleSong_FT2() : FModuleSong(FModuleTracker::FASTTRACKER_2) { }
	~FModuleSong_FT2() = default;

	// Returns true if the song has a FModuleChannel_FT2::FLAG_* flag
	bool HasFlag(int Flag) const { return (m_Flags & Flag) != 0; }
	// Returns an instrument by index
	const FModuleInstrument_FT2& GetInstrument(int i) const { return static_cast<const FModuleInstrument_FT2&>(FModuleSong::GetInstrument(i)); }

private:
	uint16 m_Flags = 0;			// FModuleChannel_FT2::FLAG_*
};
