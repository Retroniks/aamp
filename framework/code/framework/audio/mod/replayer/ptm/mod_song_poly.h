// ----------------------------------------------------------------
// File: mod_song_poly.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod.h>

// ----------------------------------------------------------------
// Class:		FModuleSong_Poly
// Description:	PolyTracker .ptm
// ----------------------------------------------------------------
class FModuleSong_Poly final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	static constexpr int MAX_INSTRUMENTS	= 255;
	static constexpr int MAX_PATTERNS		= 128;
	static constexpr int MAX_CHANNELS		= 32;
	static constexpr int NUM_ROWS			= 64;
	static constexpr int REVERSED_SAMPLE	= 1;

	// Sample type of the instrument header
	enum
	{
		SAMPLE_TYPE_LOOP					= F_BIT(2),
		SAMPLE_TYPE_PINGPONG				= F_BIT(3),
		SAMPLE_TYPE_16BIT					= F_BIT(4),
	};

	// Instrument header
	struct LInstrumentHeader
	{
		// Returns true if the GUS driver starts a voice of the instrument
		bool HasSample() const { return m_Type != 0 && m_Length > 0; }
		// Returns true if the sample loops
		bool IsLooped() const { return (m_Type & SAMPLE_TYPE_LOOP) != 0; }
		// Returns the bytes per sample
		uint32 GetSampleSize() const { return m_Type & SAMPLE_TYPE_16BIT ? 2 : 1; }

		uint32 m_Length = 0;				// Length in bytes
		uint32 m_LoopStart = 0;				// GUS loop start in bytes, the loop start - 1
		uint32 m_LoopEnd = 0;				// GUS loop end in bytes, the loop end - 1
		uint16 m_C4Speed = 0;
		uint8 m_Volume = 0;					// As stored, where above 64 plays 64 and from C0h plays 0
		uint8 m_Type = 0;					// Sample type flags
	};

public:
	FModuleSong_Poly() : FModuleSong(FModuleTracker::POLY_TRACKER) { }
	~FModuleSong_Poly() = default;

	// Returns the header of an instrument number, empty for 0 and past the last instrument
	const LInstrumentHeader& GetInstrumentHeader(int iInstrument) const { return m_aInstrumentHeaders[iInstrument]; }
	// Returns the GUS mixing rate
	uint32 GetGusRate() const { return m_GusRate; }

private:
	LInstrumentHeader m_aInstrumentHeaders[MAX_INSTRUMENTS + 1];
	uint32 m_GusRate = 44100;
};
