// ----------------------------------------------------------------
// File: mod_sequencer_xt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_sequencer.h>
#include "mod_song_xt.h"

class FModuleChannel_XT;

// ----------------------------------------------------------------
// Class:		FModuleSequencer_XT
// Description:	Following the replayer of X-Tracker 1.03
// ----------------------------------------------------------------
class FModuleSequencer_XT : public FModuleSequencer
{
	static constexpr auto MAX_TRACKS	= FModuleSong_XT::MAX_TRACKS;

public:
	// Effects of the global track
	enum
	{
		GLOBAL_TICK_FRAME_SPEED			= 1,
		GLOBAL_BPM						= 2,
		GLOBAL_BEAT						= 3,
		GLOBAL_ROW_DELAY				= 4,
		GLOBAL_FLAG						= 5,
		GLOBAL_SPEED_UP					= 6,
		GLOBAL_SPEED_DOWN				= 7,
	};

	// States of the GUS voices
	enum
	{
		VOICE_FREE,
		VOICE_FADING,
		VOICE_ACTIVE,
	};

public:
	FModuleSequencer_XT(const FModuleSong* pSong, FModuleState* pState);
	~FModuleSequencer_XT() = default;

	// Creates an X-Tracker channel
	virtual FModuleChannel* CreateChannel() override;
	// Keeps the channels for the GUS driver
	virtual void CollectVirtualChannels(const FArray<FModuleChannel*>& Channels, FArray<FModuleVirtualChannel*>& rVirtualChannels) override;

	// Starts the song at tick frame speed 33 without a BPM
	virtual bool SetStartOrder(int iOrder) override;
	// Applies the beat of the pattern to the BPM
	virtual void ResetPattern() override;
	// Runs the global track of the row
	virtual void ProcessRow() override;
	// Moves to the loop start after the order the loop ends at
	virtual bool SetNextOrder() override;
	// Sends the changes of every track to its voice
	virtual void ProcessVirtualChannels() override;

	// Returns a GUS voice for a start, the first free one or else the first that fades, -1 for none
	int AllocateVoice();
	// Fades a GUS voice out, which frees it after the tick
	void FreeVoice(int iVoice) { m_aVoiceStates[iVoice] = VOICE_FADING; }
	// Sets the frequency control of a GUS voice
	void SetVoiceFrequency(int iVoice, uint16 Frequency) { m_aVoiceFrequencies[iVoice] = Frequency; }
	// Returns the frequency control of a GUS voice, which a new voice keeps from its last note
	uint16 GetVoiceFrequency(int iVoice) const { return m_aVoiceFrequencies[iVoice]; }
	// Sets the pan of a GUS voice, -1 for a track without a voice
	void SetVoicePan(int iVoice, uint8 Pan);
	// Returns the pan of a GUS voice (0 - 15)
	uint8 GetVoicePan(int iVoice) const { return m_aVoicePans[iVoice]; }

	// Returns the shift of the effect steps, where a row has 1 << shift ticks after the first
	uint8 GetShift() const { return m_Shift; }
	// Returns the tracks of the pattern playing
	int GetNumTracks() const;
	// Returns the song
	const FModuleSong_XT* GetSong() const { return m_pSong; }

private:
	// Sets the tick frame speed, which ends the BPM
	void SetTickFrameSpeed(int Speed);
	// Sets the BPM with the ticks per beat, where a BPM of 0 or no beat keeps the tick frame speed
	void SetBpm(int Bpm);
	// Sets the ticks of a row and the GUS timer for a tick frame speed
	void SetTimer(int Speed);

private:
	const FModuleSong_XT* m_pSong;
	FArray<FModuleChannel_XT*> m_Channels;
	int32 m_TickFrameSpeed = 0;						// Rows play at this / 4 Hz
	int32 m_Bpm = 0;								// 0 when the tick frame speed sets the tempo
	uint8 m_Beat = 0;								// Ticks per beat in the high nibble
	uint8 m_Shift = 0;								// A row has 1 << shift ticks after the first

	uint16 m_aVoiceFrequencies[MAX_TRACKS] = {};	// Frequency control of each GUS voice
	uint8 m_aVoicePans[MAX_TRACKS] = {};			// Pan of each GUS voice (0 - 15)
	uint8 m_aVoiceStates[MAX_TRACKS] = {};			// VOICE_FREE, VOICE_FADING or VOICE_ACTIVE
	int m_nVoices = 0;								// A GUS voice for each track of the song and at least 14
};
