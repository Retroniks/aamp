// ----------------------------------------------------------------
// File: mod_song_xt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleSong_XT
// Description:	X-Tracker .dmf
// ----------------------------------------------------------------
class FModuleSong_XT final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	static constexpr int MAX_TRACKS		= 32;
	static constexpr int MAX_SAMPLES	= 255;
	static constexpr int CELL_SIZE		= 10;
	static constexpr int GLOBAL_SIZE	= 2;
	static constexpr int NUM_PITCHES	= 1745;

	// Bits of the info byte
	enum
	{
		INFO_VOLUME_EFFECT				= F_BIT(1),
		INFO_NOTE_EFFECT				= F_BIT(2),
		INFO_INSTRUMENT_EFFECT			= F_BIT(3),
		INFO_VOLUME						= F_BIT(4),
		INFO_NOTE						= F_BIT(5),
		INFO_INSTRUMENT					= F_BIT(6),
		INFO_COUNTER					= F_BIT(7),
	};

	// Offsets in the cell of a track
	enum
	{
		CELL_INFO,
		CELL_INSTRUMENT,
		CELL_NOTE,
		CELL_VOLUME,
		CELL_INSTRUMENT_EFFECT,
		CELL_INSTRUMENT_DATA,
		CELL_NOTE_EFFECT,
		CELL_NOTE_DATA,
		CELL_VOLUME_EFFECT,
		CELL_VOLUME_DATA,
	};

	// Offsets in the global cell of a row
	enum
	{
		GLOBAL_EFFECT,
		GLOBAL_DATA,
	};

	// Sample header, in samples for a 16-bit sample
	struct LSampleHeader
	{
		uint32 m_Length = 0;
		uint32 m_LoopStart = 0;
		uint32 m_LoopEnd = 0;
		uint16 m_C3Frequency = 0;						// Hz at C-3
		uint8 m_Volume = 0;								// 0 - 255
		bool m_bLoop = false;
		bool m_bData = false;							// The sample is in GUS memory
	};

public:
	FModuleSong_XT() : FModuleSong(FModuleTracker::X_TRACKER) { }
	~FModuleSong_XT() = default;

	// Returns the header of a sample number, where number 0 and the samples without data are empty
	const LSampleHeader& GetSampleHeader(int iSample) const { return m_aSampleHeaders[iSample]; }
	// Returns the cell of a track on a row of a pattern
	const uint8* GetCell(int iPattern, int Row, int iTrack) const;
	// Returns the global cell of a row of a pattern
	const uint8* GetGlobalCell(int iPattern, int Row) const;
	// Returns the tracks of a pattern
	int GetNumTracks(int iPattern) const { return m_PatternTracks[iPattern]; }
	// Returns the beat of a pattern, with the ticks per beat in the high nibble
	uint8 GetBeat(int iPattern) const { return m_PatternBeats[iPattern]; }
	// Returns the order the sequencer loop ends at
	int GetLoopEnd() const { return m_LoopEnd; }
	// Returns the GUS frequency factor of a pitch in 1/16 semitones, 1024 at C-3
	uint16 GetPitchFactor(int Pitch) const { return Pitch < NUM_PITCHES ? m_aPitchFactors[Pitch] : 0xFFFF; }
	// Returns the rate GUS mixes at with a voice for each track
	uint32 GetGusRate() const { return m_GusRate; }

private:
	FArray<FArray<uint8>> m_PatternCells;				// Rows of each pattern, the global cell and the cells of the tracks
	FArray<uint8> m_PatternTracks;
	FArray<uint8> m_PatternBeats;
	LSampleHeader m_aSampleHeaders[MAX_SAMPLES + 1];	// Sample headers by sample number
	uint16 m_aPitchFactors[NUM_PITCHES] = {};			// GUS frequency factors by pitch, 1024 at C-3
	uint32 m_GusRate = 44100;							// Output rate of the GUS
	uint16 m_LoopEnd = 0;								// Order the sequencer jumps to the loop start after
};

// ----------------------------------------------------------------
// Function:	GetCell
// Description:	N/A
// ----------------------------------------------------------------
inline const uint8* FModuleSong_XT::GetCell(const int iPattern, const int Row, const int iTrack) const
{
	const int RowSize = GLOBAL_SIZE + m_PatternTracks[iPattern] * CELL_SIZE;

	return &m_PatternCells[iPattern][Row * RowSize + GLOBAL_SIZE + iTrack * CELL_SIZE];
}

// ----------------------------------------------------------------
// Function:	GetGlobalCell
// Description:	N/A
// ----------------------------------------------------------------
inline const uint8* FModuleSong_XT::GetGlobalCell(const int iPattern, const int Row) const
{
	const int RowSize = GLOBAL_SIZE + m_PatternTracks[iPattern] * CELL_SIZE;

	return &m_PatternCells[iPattern][Row * RowSize];
}
