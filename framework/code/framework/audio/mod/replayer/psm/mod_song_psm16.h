// ----------------------------------------------------------------
// File: mod_song_psm16.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod_song_psm.h"

// ----------------------------------------------------------------
// Class:		FModuleSong_PSM16
// Description:	Epic MegaGames MASI .psm older format
// ----------------------------------------------------------------
class FModuleSong_PSM16 final : public FModuleSong
{
	friend class FModuleSongLoader;

public:
	static constexpr int MAX_SAMPLES = FModuleSong_PSM::MAX_SAMPLES;
	static constexpr int MAX_CHANNELS = FModuleSong_PSM::MAX_CHANNELS;

	// Sample header for replayer
	struct LSampleHeader
	{
		uint16 m_C2Frequency = 0;
		uint8 m_Volume = 0;								// 0 - 64, may be higher
		uint8 m_Finetune = 0;							// Finetune in the low nibble
		bool m_bPlayable = false;						// Has data
	};

	FModuleSong_PSM16() : FModuleSong(FModuleTracker::MASI_OLD) { }
	~FModuleSong_PSM16() = default;

	// Returns the sample header of a sample number - 1
	const LSampleHeader& GetSampleHeader(int i) const { return m_aSampleHeaders[i]; }
	// Returns the order index that goes back to 0, the order list length - 2
	int GetOrderWrap() const { return m_OrderWrap; }
	// Returns the number of channels that run their effects, the rest only read their events
	int GetNumPlayChannels() const { return m_nPlayChannels; }
	// Returns the pan of a play channel (0 - 15)
	int GetChannelPanning(int i) const { return m_aChannelPanning[i]; }

private:
	LSampleHeader m_aSampleHeaders[MAX_SAMPLES];		// Sample headers by sample number - 1
	uint16 m_OrderWrap = 0;								// The order index that goes back to 0
	uint8 m_nPlayChannels = 0;							// Number of channels that run their effects
	uint8 m_aChannelPanning[MAX_CHANNELS] = { };		// Pan of each play channel, 0 - 15
};
