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
// Description:	Song flow of the emulated tracker
// ----------------------------------------------------------------
class FModuleSequencer
{
	F_DELETE_COPY_MOVE_ASSIGN(FModuleSequencer);

public:
	explicit FModuleSequencer(FModuleState* pState);
	virtual ~FModuleSequencer() = default;

	// Creates the sequencer of the tracker the song emulates
	static FUniquePtr<FModuleSequencer> Create(const FModuleSong* pSong, FModuleState* pState);

	// Creates a channel of the emulated tracker
	virtual FModuleChannel* CreateChannel() pure;
	// Collects the virtual channels to mix in index order. Each channel is a virtual channel itself by default
	virtual void CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels);
	// Collects channel indices in process order (default is index order)
	virtual void CollectProcessOrder(int nChannels, FArray<int>& rProcessOrder);

	// Moves to the order the song starts at. Returns false if no pattern can play from it
	virtual bool SetStartOrder(int iOrder);
	// Called every time a new pattern is played
	virtual void ResetPattern() { }
	// Called on tick 0 of a row before the channels read it
	virtual void ProcessRow() { }
	// Applies the jumps of the previous row on tick 0. Returns true if the position moved. A tracker without jumps never moves
	virtual bool ResetRow() { return false; }
	// Counts down a pattern delay on tick 0. Returns true if the current row repeats instead of a new row being read
	virtual bool StepPatternDelay();
	// Moves to the next order at the end of a pattern. Returns false if the song has ended
	virtual bool SetNextOrder();
	// Called every tick after the channels are processed and before the mixer changes of the virtual channels are applied
	virtual void ProcessVirtualChannels() { }
	// Returns the pattern loop state in one value for a tracker that keeps it outside the channels, 0 when no loop runs
	virtual uint32 GetPatternLoopState() const { return 0; }

protected:
	// Called in place of ResetRow on tick 0 of a repeated pattern delay row
	virtual void ResetPatternDelayRow() { }

protected:
	FModuleState* m_pState;

	int m_PatternDelay = 0;				// Repeats of the current row left, which the subclass sets for a pattern delay
};
