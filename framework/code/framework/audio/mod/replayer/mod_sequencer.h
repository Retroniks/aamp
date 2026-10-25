// ----------------------------------------------------------------
// File: mod_sequencer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include "mod.h"

class FModuleChannel;
class FModuleVirtualChannel;
class FModuleState;

// ----------------------------------------------------------------
// Class:		FModuleSequencer
// Description:	Song flow of the emulated tracker, subclassed per tracker. The base class follows Pro Tracker
// ----------------------------------------------------------------
class FModuleSequencer
{
	F_DELETE_COPY_MOVE_ASSIGN(FModuleSequencer);

public:
	FModuleSequencer(const FModuleSong* pSong, FModuleState* pState);
	virtual ~FModuleSequencer() = default;

	// Creates the sequencer of the tracker the song emulates
	static FUniquePtr<FModuleSequencer> Create(const FModuleSong* pSong, FModuleState* pState);

	// Creates a channel of the emulated tracker
	virtual FModuleChannel* CreateChannel() pure;
	// Collects the virtual channels to mix in index order. Each channel is its own virtual channel by default
	virtual void CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels);

	// Moves to the order the song starts at. Returns false if no pattern can play from it
	virtual bool SetStartOrder(int iOrder);
	// Called every time a new pattern is played
	virtual void ResetPattern() { }
	// Applies the break, jump or repeat of the previous row on tick 0. Returns true if the position moved
	virtual bool ResetRow();
	// Counts down a pattern delay on tick 0. Returns true if the current row repeats instead of a new row being read
	virtual bool StepPatternDelay();
	// Moves to the next order at the end of a pattern. Returns false if the song has ended
	virtual bool SetNextOrder();
	// Called every tick after the channels are processed and before the mixer changes of the virtual channels are applied
	virtual void ProcessVirtualChannels() { }
	// Returns the pattern loop state in one value for a tracker that keeps it outside the channels
	virtual uint32 GetPatternLoopState() const { return 0; }

	// Set global volume (0 - 64)
	virtual void SetGlobalVolume(int GlobalVolume);
	// Jump to an order after the current row
	virtual void SetPatternJump(int iOrder);
	// Break to a row of the next order after the current row
	virtual void SetPatternBreak(int Row);
	// Jump back to a row of the pattern after the current row
	virtual void SetPatternRepeatPos(int Row);
	// Repeat the current row a number of times after it has played
	virtual void SetPatternDelay(int Delay);

protected:
	// Called in place of ResetRow on tick 0 of a repeated pattern delay row
	virtual void ResetPatternDelayRow() { }

	// Sets the order a jump goes to
	void SetPatternJumpOrder(int iOrder);
	// Moves to the order of the break or jump at a row. Returns true if the position moved
	bool ApplyPatternBreak(int Row);
	// Clears the break, jump and repeat of the current row
	void ClearPatternJumps();
	// Returns the song
	const FModuleSong* GetSong() const { return m_pSong; }

protected:
	FModuleState* m_pState;

	int m_PatternBreakRow = 0;			// Row the next order starts at after a break or jump on the current row
	int m_PatternBreakOrder = -1;		// Order a jump on the current row goes to, -1 for the next order
	int m_PatternRepeatPos = -1;		// Row a pattern loop on the current row jumps back to, -1 for none
	int m_PatternDelay = 0;				// Repeats of the current row left
	bool m_bPatternBreak = false;		// Used both for break and jump

private:
	const FModuleSong* m_pSong;
};
