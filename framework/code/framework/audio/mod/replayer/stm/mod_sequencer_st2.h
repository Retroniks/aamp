// ----------------------------------------------------------------
// File: mod_sequencer_st2.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_st2.h"

// ----------------------------------------------------------------
// Class:		FModuleSequencer_ST2
// Description:	Following the replayer of Scream Tracker 2.21
// ----------------------------------------------------------------
class FModuleSequencer_ST2 : public FModuleSequencer
{
public:
	FModuleSequencer_ST2(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_ST2() = default;

	// Creates a Scream Tracker 2 channel
	virtual FModuleChannel* CreateChannel() override;

	// Sets the tempo of the header and enters the order
	virtual bool SetStartOrder(int iOrder) override;
	// Enters the next order after a pattern break
	virtual bool ResetRow() override;
	// Enters the next order at the end of the pattern. Returns false if the song has ended
	virtual bool SetNextOrder() override;
	// Sets the length of the tick, which a tempo change reaches a tick late
	virtual void ProcessVirtualChannels() override;

	// Effect: Sets the speed and tempo from a tempo byte
	void DoSetTempo(uint8 Tempo);
	// Effect: Sets the order that plays after the pattern
	void DoPatternJump(int iOrder);
	// Effect: Ends the pattern after the row
	void DoPatternBreak();

	// Sets the C2 rate of a sample loaded on the row
	void SetRowC2Frequency(uint16 C2Frequency) { m_RowC2Frequency = C2Frequency; }
	// Returns the C2 rate of the last sample loaded on the row
	uint16 GetRowC2Frequency() const { return m_RowC2Frequency; }
	// Returns the ticks per second of the last tick
	uint8 GetPlayedTickRate() const { return m_PlayedTickRate; }
	// Returns the song
	const FModuleSong_ST2* GetSong() const { return m_pSong; }

	// Returns the ticks per second of a tempo byte, at least 1
	static int GetTickRate(uint8 Tempo);

private:
	// Enters the order of the next order index. Returns false if the section ends
	bool EnterNextOrder();

private:
	const FModuleSong_ST2* m_pSong;
	uint16 m_iNextOrder = 0;									// Order index that plays after the pattern
	uint16 m_iFirstOrder = 0;									// Order index a 99 goes back to
	uint16 m_RowC2Frequency = FModuleSong_ST2::C2_FREQUENCY;	// C2 rate of the last sample loaded on the row
	uint8 m_TickRate = 0;										// Ticks per second of the tick
	uint8 m_NextTickRate = 0;									// Ticks per second of the next tick
	uint8 m_PlayedTickRate = 0;									// Ticks per second of the last tick
	bool m_bChangePattern = false;								// The next row enters the next order
	bool m_bEnded = false;										// The song ends
};
