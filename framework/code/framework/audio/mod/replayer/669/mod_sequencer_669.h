// ----------------------------------------------------------------
// File: mod_sequencer_669.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_669.h"

// ----------------------------------------------------------------
// Class:		FModuleSequencer_669
// Description:	Following the replayer of Composer 669 v1.3
// ----------------------------------------------------------------
class FModuleSequencer_669 : public FModuleSequencer
{
public:
	FModuleSequencer_669(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_669() = default;

	// Creates a Composer 669 channel
	virtual FModuleChannel* CreateChannel() override;
	// Starts the song at the tick rate of the Sound Blaster
	virtual bool SetStartOrder(int iOrder) override;
	// Sets the speed to the tempo of the pattern
	virtual void ResetPattern() override;

	// Effect: Sets the speed until the next order
	void DoSetTempo(uint8 Param);

	// Returns the song
	const FModuleSong_669* GetSong() const { return m_pSong; }

private:
	const FModuleSong_669* m_pSong;
};
