// ----------------------------------------------------------------
// File: mod_sequencer_mt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_mt.h"

// ----------------------------------------------------------------
// Class:		FModuleSequencer_MT
// Description:	Following the replayer of MultiTracker 1.01b on GUS
// ----------------------------------------------------------------
class FModuleSequencer_MT : public FModuleSequencer
{
public:
	FModuleSequencer_MT(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_MT() = default;

	// Creates a MultiTracker channel
	virtual FModuleChannel* CreateChannel() override;

	// Starts the song at speed 6 and BPM 125 with the finetunes of the samples
	virtual bool SetStartOrder(int iOrder) override;
	// Starts a row with the last tick of the previous row
	virtual bool ResetRow() override;
	// Flags that the next row starts with the last tick of this one
	virtual void ProcessVirtualChannels() override { m_bTickDue = true; }

	// Effect: Sets the speed below 20h and the BPM from 20h
	void DoSetTempo(uint8 Param);
	// Effect: Jumps to row 0 of an order after the row
	void DoPatternJump(int iOrder);
	// Effect: Breaks to a row of the next order after the row
	void DoPatternBreak(int Row);
	// Effect: Waits for a number of rows - 1 before the next row
	void DoPatternDelay(int nRows);
	// Effect: Sets the finetune of a sample number for the rest of the song
	void SetFineTune(int iInstrument, sint8 FineTune) { m_aFineTune[iInstrument] = FineTune; }

	// Returns the finetune of a sample number
	sint8 GetFineTune(int iInstrument) const { return m_aFineTune[iInstrument]; }
	// Returns the tick counter of the tick a row starts with, 0 for none
	uint8 GetRowTickCounter() const { return m_RowTickCounter; }
	// Returns the song
	const FModuleSong_MT* GetSong() const { return m_pSong; }

protected:
	// Starts a repeated row with the last tick of the previous row
	virtual void ResetPatternDelayRow() override;

private:
	// Sets the ticks of a row and the tempo that makes them as long as the row of the GUS timer
	void SetRowTiming();

private:
	const FModuleSong_MT* m_pSong;
	int m_PatternBreakRow = 0;								// Row the next order starts at after a break or jump on the row
	int m_PatternBreakOrder = -1;							// Order a jump on the row goes to, -1 for the next order
	uint16 m_Tempo = 125;									// BPM of the GUS timer, which a speed sets to 750 / speed
	uint8 m_Speed = 6;										// Speed of the last F command below 20h
	uint8 m_RowTickCounter = 0;								// Tick counter of the tick the row starts with, 0 for none
	sint8 m_aFineTune[FModuleSong_MT::MAX_SAMPLES + 1];	// Finetune by sample number, which E5x changes
	bool m_bSpeedTiming = true;								// The last F command set the speed, which times the row in ticks
	bool m_bTickDue = false;								// The next row starts with a tick
	bool m_bPatternBreak = false;							// A break or jump on the row moves to another order
};
