// ----------------------------------------------------------------
// File: mod_sequencer_dt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_dt.h"

class FModuleChannel_DT;

// ----------------------------------------------------------------
// Class:		FModuleSequencer_DT
// Description:	Following the replayer of Digitrakker 3.2
// ----------------------------------------------------------------
class FModuleSequencer_DT : public FModuleSequencer
{
public:
	FModuleSequencer_DT(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_DT() = default;

	// Creates a Digitrakker channel
	virtual FModuleChannel* CreateChannel() override;
	// Keeps the channels for the GUS driver
	virtual void CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels) override;

	// Starts the song with the header values and no jump
	virtual bool SetStartOrder(int iOrder) override;
	// Moves on from the row that played
	virtual bool ResetRow() override;
	// Counts down a pattern delay and flags the repeated row
	virtual bool StepPatternDelay() override;
	// Moves to the next order
	virtual bool SetNextOrder() override;
	// Updates the envelopes and runs the GUS driver of every channel
	virtual void ProcessVirtualChannels() override;

	// Effect: Sets the speed
	void DoSetSpeed(uint8 Speed);
	// Effect: Sets the BPM, below 3 it stops the song
	void DoSetTempo(uint8 Tempo);
	// Effect: Jumps to an order of the song after the row
	void DoPositionJump(uint8 iOrder);
	// Effect: Breaks to a row given in decimal of the next order after the row
	void DoPatternBreak(uint8 Param);
	// Effect: Goes back to the row after a loop row
	void DoPatternLoop(uint16 LoopRow);
	// Effect: Repeats the row a number of times
	void DoPatternDelay(uint8 nRows) { m_PatternDelay = nRows; }
	// Effect: Sets the main volume, 1 - 255
	void SetMainVolume(uint8 Volume) { m_MainVolume = Volume; }
	// Effect: Sets the vibrato wave of every channel
	void SetVibratoWave(uint8 Wave) { m_VibratoWave = Wave; }
	// Effect: Sets the tremolo wave of every channel
	void SetTremoloWave(uint8 Wave) { m_TremoloWave = Wave; }
	// Effect: Sets the pan of a channel (0 - 127), keeping whether the channel is off
	void SetPan(int iChannel, uint8 Pan) { m_aPans[iChannel] = uint8((m_aPans[iChannel] & FModuleSong_DT::PAN_OFF) | (Pan & 0x7F)); }
	// Sets the pan of a channel to the pan of an instrument
	void SetInstrumentPan(int iChannel, uint8 Pan) { m_aPans[iChannel] = uint8((m_aPans[iChannel] & FModuleSong_DT::PAN_OFF) | Pan); }

	// Returns true if a row repeats for a pattern delay
	bool IsRepeatingRow() const { return m_bRepeatingRow; }
	// Returns the speed as Digitrakker keeps it, 0 for 256 ticks
	uint8 GetSpeed() const { return m_Speed; }
	// Returns the main volume (0 - 255)
	uint8 GetMainVolume() const { return m_MainVolume; }
	// Returns the vibrato wave, 0 sine, 1 ramp and 2 or 3 square
	uint8 GetVibratoWave() const { return m_VibratoWave; }
	// Returns the tremolo wave
	uint8 GetTremoloWave() const { return m_TremoloWave; }
	// Returns the pan of a channel (0 - 127), with PAN_OFF for a channel that is off
	uint8 GetPan(int iChannel) const { return m_aPans[iChannel]; }
	// Returns the row the next row moves on from
	int GetRowVariable() const { return m_RowVariable; }
	// Returns the song
	const FModuleSong_DT* GetSong() const { return m_pSong; }

private:
	// Sets the tempo of the timer for a BPM
	void SetTimerTempo(uint8 Tempo);
	// Sets the speed of the state, 0 while the song is stopped
	void ApplySpeed();

private:
	const FModuleSong_DT* m_pSong;
	FArray<FModuleChannel_DT*> m_Channels;			// Channels in the order the driver runs them
	int m_RowVariable = 0;							// Row the next row moves on from
	int m_iDigitrakkerOrder = 0;					// Order Digitrakker is at, the one before the target after a jump
	uint8 m_BreakRow = 0;							// Row of the next order
	uint8 m_Speed = 6;								// Speed byte, where 0 plays 256 ticks
	uint8 m_MainVolume = 255;
	uint8 m_VibratoWave = 0;
	uint8 m_TremoloWave = 0;
	uint8 m_aPans[FModuleSong_DT::MAX_CHANNELS] = {};
	bool m_bRowRead = false;						// A row was read
	bool m_bRowAdvance = true;						// The next row moves on, else it goes to row 0
	bool m_bStopped = false;						// The BPM is below 3 and the timer never ticks
	bool m_bJump = false;							// A jump set the order
	bool m_bRepeatingRow = false;					// The row repeats for a pattern delay
};
