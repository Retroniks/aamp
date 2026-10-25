// ----------------------------------------------------------------
// File: mod_song_st2.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleSong_ST2
// Description:	Scream Tracker 2 .stm
// ----------------------------------------------------------------
class FModuleSong_ST2 final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	static constexpr int MAX_SAMPLES = 31;
	static constexpr int MAX_PATTERNS = 64;
	static constexpr int NUM_CHANNELS = 4;
	static constexpr int NUM_ROWS = 64;
	static constexpr uint16 C2_FREQUENCY = 8448;
	static constexpr uint16 NO_LOOP = 0xFFFF;

	// Sample header for replayer
	struct LSampleHeader
	{
		uint16 m_C2Frequency = C2_FREQUENCY;
		uint16 m_LoopStart = NO_LOOP;				// NO_LOOP without a loop
		uint16 m_LoopEnd = 0;						// Loop end, or the length without a loop
		uint8 m_Volume = 0;							// 0 - 64, silent above
	};

	FModuleSong_ST2() : FModuleSong(TRACKER_ST2) { }
	~FModuleSong_ST2() = default;

	// Returns the sample header of a sample number - 1
	const LSampleHeader& GetSampleHeader(int i) const { return m_aSampleHeaders[i]; }
	// Returns the tempo byte the song starts with, the speed in the high and the tempo in the low nibble
	uint8 GetTempoByte() const { return m_TempoByte; }
	// Returns true if the order list ends at a 98, which stops the song, else at a 99 that plays the first order again
	bool IsEndStop() const { return m_bEndStop; }

private:
	LSampleHeader m_aSampleHeaders[MAX_SAMPLES];	// Sample headers by sample number - 1
	uint8 m_TempoByte = 0;							// Tempo byte of the header
	bool m_bEndStop = false;						// The order list ends at a 98
};
