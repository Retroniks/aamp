// ----------------------------------------------------------------
// File: mod_sequencer_pt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_pt.h"

// ----------------------------------------------------------------
// Class:		FModuleSequencer_PT
// Description:	Pro Tracker song flow
// ----------------------------------------------------------------
class FModuleSequencer_PT : public FModuleSequencer
{
public:
	FModuleSequencer_PT(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_PT() = default;

	// Creates a Pro Tracker channel
	virtual FModuleChannel* CreateChannel() override;
	// Applies the break or jump of the previous row on tick 0, where a pattern loop on the row wins
	virtual bool ResetRow() override;

	// Jump to an order after the current row
	void SetPatternJump(int iOrder);
	// Break to a row of the next order after the current row
	void SetPatternBreak(int Row);
	// Jump back to a row of the pattern after the current row
	void SetPatternRepeatPos(int Row) { m_PatternRepeatPos = Row; }
	// Repeat the current row a number of times after it has played
	void SetPatternDelay(int Delay) { m_PatternDelay = Delay; }

	// Returns the song
	const FModuleSong_PT* GetSong() const { return m_pSong; }

private:
	const FModuleSong_PT* m_pSong;
	int m_PatternBreakRow = 0;			// Row the next order starts at after a break or jump on the current row
	int m_PatternBreakOrder = -1;		// Order a jump on the current row goes to, -1 for the next order
	int m_PatternRepeatPos = -1;		// Row a pattern loop on the current row jumps back to, -1 for none
	bool m_bPatternBreak = false;		// Used both for break and jump
};
