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
	static constexpr int ORDER_SEPARATOR	= 0xFE;		// +++
	static constexpr int ORDER_END			= 0xFF;		// ---

	FModuleSequencer_ST3(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_ST3() = default;

	// Creates a Scream Tracker 3 channel
	virtual FModuleChannel* CreateChannel() override;

	// Moves to the first order from iOrder that plays a pattern
	virtual bool SetStartOrder(int iOrder) override;
	// Resets the pattern loop
	virtual void ResetPattern() override;
	// Drops a break on a row that repeats
	virtual bool ResetRow() override;
	// Marks the row as a pattern delay repeat
	virtual void ResetPatternDelayRow() override;
	// Moves to the next order that plays a pattern
	virtual bool SetNextOrder() override;
	// Returns the global pattern loop and the break it defers in one value
	virtual uint32 GetPatternLoopState() const override;

	// Set global volume without applying it to playing voices
	virtual void SetGlobalVolume(int GlobalVolume) override;
	// Jump to an order after the current row, keeping the row of a break
	virtual void SetPatternJump(int iOrder) override;
	// Break to a row of the next order, deferred to the end of a pattern loop
	virtual void SetPatternBreak(int Row) override;
	// Pattern delay, only the first on a row is used
	virtual void SetPatternDelay(int Delay) override;

	// Returns the global volume (0 - 64)
	int GetGlobalVolume() const;
	// Pattern loop (SBx) on the current row
	void DoPatternRepeat(int Count);

private:
	// Returns the first order from iOrder that plays a pattern
	int FindOrder(int iOrder, bool bWrap) const;

private:
	// Pattern loop is global in ST3
	int32 m_PatternLoopStart;
	int32 m_PatternLoopCount;
	int32 m_DeferredPatternBreak;
	bool m_bPatternDelayRow;
};
