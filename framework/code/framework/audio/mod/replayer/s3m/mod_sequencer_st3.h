// ----------------------------------------------------------------
// File: mod_sequencer_st3.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>

// ----------------------------------------------------------------
// Class:		FModuleSequencer_ST3
// Description:	Scream Tracker 3 song flow
// ----------------------------------------------------------------
class FModuleSequencer_ST3 : public FModuleSequencer
{
public:
	FModuleSequencer_ST3(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_ST3() = default;

	// Creates a Scream Tracker 3 channel
	virtual FModuleChannel* CreateChannel() override;

	// Resets the pattern loop
	virtual void ResetPattern() override;
	// Drops a break on a row that repeats
	virtual bool ResetRow() override;

	// Set global volume without applying it to playing voices
	virtual void SetGlobalVolume(int GlobalVolume) override;
	// Jump to an order after the current row, keeping the row of a break
	virtual void SetPatternJump(int iOrder) override;
	// Break to a row of the next order, deferred to the end of a pattern loop
	virtual void SetPatternBreak(int Row) override;
	// Pattern delay, only the first on a row is used
	virtual void SetPatternDelay(int Delay) override;

	// Cancel a pattern break deferred by a pattern loop
	void CancelDeferredPatternBreak() { m_DeferredPatternBreak = -1; }
	// Pattern loop (SBx) on the current row
	void DoPatternRepeat(int Count);

private:
	// Pattern loop is global in ST3
	int32 m_PatternLoopStart;
	int32 m_PatternLoopCount;
	int32 m_DeferredPatternBreak;
};
