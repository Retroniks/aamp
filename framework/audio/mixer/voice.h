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

	FVoice(FSubmixVoice* pSend, int MixingSampleRate);

public:
	~FVoice();

	// Start voice at the specified offset
	bool Start(uint SampleOffset);
	// Stop voice with a short fade out
	bool Stop();
	// Resume a stopped voice
	bool Resume();

	// Set volume
	void SetVolume(fp32 Left, fp32 Right);
	// Set sample rate
	void SetSampleRate(uint);
	// Set waveform and looping parameters
	void SetWaveform(const FWaveform*);

	// Returns true if currently playing
	bool IsPlaying() const;

	// Mix audio
	void Mix(fp32* pBuffer, int nFrames, int nSamples, int nChannels);

private:
	FSubmixVoice* m_pSend;
	FWaveform const* m_pWaveform;
	uint64 m_MixingSampleRateRcp;
	sint64 m_Position;
	sint64 m_ResumePosition;
	sint32 m_Speed;
	uint32 m_SampleRate;
	uint8 m_Flags;

	fp32 m_VolumeL;
	fp32 m_VolumeR;
	fp32 m_CurrentVolumeL;
	fp32 m_CurrentVolumeR;

	// Internal
	sint64 m_ScaledDataLength;	// To avoid divisions/shifts in inner loop
	sint64 m_ScaledLoopStart;
	sint64 m_ScaledLoopEnd;
};
