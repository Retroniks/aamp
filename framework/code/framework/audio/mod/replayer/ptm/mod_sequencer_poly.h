// ----------------------------------------------------------------
// File: mod_sequencer_poly.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_poly.h"

// ----------------------------------------------------------------
// Class:		FModuleSequencer_Poly
// Description:	Following the replayer of PolyTracker
// ----------------------------------------------------------------
class FModuleSequencer_Poly : public FModuleSequencer
{
public:
	FModuleSequencer_Poly(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_Poly() = default;

	// Creates a PolyTracker channel
	virtual FModuleChannel* CreateChannel() override;

	// Starts the song with no jump, pattern delay or pattern loop
	virtual bool SetStartOrder(int iOrder) override;
	// Applies the jump of the previous row
	virtual bool ResetRow() override;
	// Counts down a pattern delay and flags the repeated row
	virtual bool StepPatternDelay() override;
	// The GUS driver has the global volume of the tick
	virtual void ProcessVirtualChannels() override { m_SentGlobalVolume = m_GlobalVolume; }
	// Returns the pattern loop row, count and whether it loops
	virtual uint32 GetPatternLoopState() const override;

	// Effect: Sets the speed up to 20h and the BPM above it
	void DoSetSpeed(uint8 Param);
	// Effect: Jumps to row 0 of an order in the order list after the row
	void DoPositionJump(uint8 iOrder);
	// Effect: Breaks to a row of the next order after the row, except on the last row
	void DoPatternBreak(uint8 Row, int PlayingRow);
	// Effect: Sets the pattern loop row for 0, else jumps back to it a number of times
	void DoPatternLoop(uint8 Count, int PlayingRow);
	// Effect: Repeats the row a number of times, except on a repeated row
	void DoPatternDelay(uint8 nRows);
	// Effect: Sets the global volume
	void DoGlobalVolume(uint8 Param) { m_GlobalVolume = FMin(Param, uint8(64)); }

	// Returns true if the global volume changed during the tick
	bool IsGlobalVolumeChanged() const { return m_GlobalVolume != m_SentGlobalVolume; }
	// Returns the global volume (0 - 64)
	int GetGlobalVolume() const { return m_GlobalVolume; }
	// Returns the song
	const FModuleSong_Poly* GetSong() const { return m_pSong; }

private:
	// Sets the jump of the row, replacing an earlier one
	void SetJump(int iOrder, int Row, bool bLoop);
	// Returns the order PolyTracker is at during a row, the next order on the last row
	int GetPlayingOrder(int PlayingRow) const;

private:
	const FModuleSong_Poly* m_pSong;
	int m_JumpOrder = -1;				// Order the next row jumps to, -1 for none
	int m_JumpRow = 0;					// Row the next row jumps to
	int m_LoopRow = 0;					// Row a pattern loop goes back to
	uint8 m_LoopCount = 0;				// Loops left, which stays when the loop ends
	uint8 m_GlobalVolume = 64;			// 0 - 64
	uint8 m_SentGlobalVolume = 64;		// Global volume of the last tick
	bool m_bJumpLoop = false;			// The jump is a pattern loop
	bool m_bLoop = false;				// A pattern loop counts down
	bool m_bRepeatingRow = false;		// The row repeats for a pattern delay
};
