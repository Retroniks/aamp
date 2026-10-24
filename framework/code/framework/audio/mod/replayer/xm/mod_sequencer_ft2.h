// ----------------------------------------------------------------
// File: mod_sequencer_ft2.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_ft2.h"

// ----------------------------------------------------------------
// Class:		FModuleSequencer_FT2
// Description:	Fast Tracker II song flow
// ----------------------------------------------------------------
class FModuleSequencer_FT2 : public FModuleSequencer
{
public:
	FModuleSequencer_FT2(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_FT2() = default;

	// Creates a Fast Tracker II channel
	virtual FModuleChannel* CreateChannel() override;
	// Returns the song
	const FModuleSong_FT2* GetSong() const { return static_cast<const FModuleSong_FT2*>(FModuleSequencer::GetSong()); }

	// Starts a new order at the shared break row and drops a repeat on a row that breaks
	virtual bool ResetRow() override;
	// Starts the next order at the shared break row
	virtual bool SetNextOrder() override;

	// Jump to an order after the current row
	virtual void SetPatternJump(int iOrder) override;
	// Break to a row of the next order after the current row
	virtual void SetPatternBreak(int Row) override;
	// Jump back to a row of the pattern after the current row
	virtual void SetPatternRepeatPos(int Row) override;

private:
	// Applies the break, jump or repeat of a pattern delay row after its first pass
	virtual void ResetPatternDelayRow() override;

private:
	int m_BreakPos = 0;	// Row that E6x, Bxx and Dxx share in place of m_PatternBreakRow, used and cleared by the next order change
};
