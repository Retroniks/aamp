// ----------------------------------------------------------------
// File: voice.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FWaveform;
class FSubmixVoice;

// ----------------------------------------------------------------
// Class:		FVoice
// Description: N/A
// ----------------------------------------------------------------
class FVoice
{
	F_DISALLOW_COPY_AND_ASSIGN(FVoice);

	friend class FMixer;

	enum LFlags
	{
		FLAG_PLAYING	= F_BIT(0), // Currently playing
		FLAG_STOPPING	= F_BIT(1),	// Pending stop (fading out)
		FLAG_REVERSE	= F_BIT(2), // Is playing in reverse
		FLAG_CAN_RESUME	= F_BIT(3), // Was stopped and can be resumed
	};

	FVoice(FSubmixVoice* pSend, int MixingSampleRate);

public:
	enum LPlayMode
	{
		PLAYMODE_ONE_SHOT,
		PLAYMODE_LOOP_FORWARD,
		PLAYMODE_LOOP_PINGPONG
	};

	~FVoice();

	// Start voice at the specified offset
	bool Start(uint SampleOffset);
	// Stop voice with a short fade out
	bool Stop();
	// Resume a stopped voice
	bool Resume();

	// Set volume
	void SetVolume(int);
	// REMOVE
	void SetPanning(int);
	// Set sample rate
	void SetSampleRate(uint);
	// Set waveform and looping parameters
	void SetWaveform(const FWaveform*, LPlayMode, uint LoopStart, uint LoopEnd);

	// Returns true if currently playing
	bool IsPlaying() const { return (m_Flags & FLAG_PLAYING) != 0; }
	// Returns the current volume
	int GetVolume() const { return m_Volume; }
	// REMOVE
	int GetPanning() const { return m_Panning; }
	// Returns the current sample position
	int GetPosition() const;

	// Mix audio
	void Mix(int32* pBuffer, int nFrames, int nChannels);

private:
	// Step 
	void Step();

private:
	FSubmixVoice* m_pSend;
	FWaveform const* m_pWaveform;
	uint64 m_MixingSampleRateRcp;
	sint64 m_Position;
	sint64 m_ResumePosition;
	sint32 m_Speed;
	uint32 m_SampleRate;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	sint8 m_Panning;			// -64 - 64, 0 = center
	uint8 m_Volume;				// 0 - 255, 128 = natural
	uint8 m_Flags;
	LPlayMode m_PlayMode : 8;

	// Internal
	uint16 m_InternalVolumeL;	// Left volume; Calculated from m_Volume and m_Panning
	uint16 m_InternalVolumeR;	// Right volume
	sint64 m_ScaledDataLength;	// To avoid divisions/shifts in inner loop
	sint64 m_ScaledLoopStart;
	sint64 m_ScaledLoopEnd;
};
