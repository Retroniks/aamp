// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include "submixvoice.h"

class FVoice;

// ----------------------------------------------------------------
// Class:		FMusicCallback
// Description: Callback for background music playback
// ----------------------------------------------------------------
class FMusicCallback
{
public:
	virtual ~FMusicCallback() { }
	// Returns the number of beats per minute. 125 BPM equals 50 hz
	virtual int	GetTempo() const pure;
	// Called for each tick
	virtual void RenderTick() pure;
};

// ----------------------------------------------------------------
// Class:		FMixer
// Description: N/A
// ----------------------------------------------------------------
class FMixer
{
public:
	FMixer();
	~FMixer();

	// Initialize mixer
	void Initialize(int nFrames, int nChannels, int SampleRate);
	// Mix audio
	const int32* Mix(int nFrames);

	// Create a new voice
	FVoice* CreateVoice(FSubmixVoice& rSend);
	// Create a new sub-mix voice
	FSubmixVoice* CreateSubmixVoice(FSubmixVoice& rSend);
	// Set music callback, nullptr to disable
	void SetMusicCallback(FMusicCallback*);

	// Returns the sample rate
	int GetSampleRate() const { return m_SampleRate; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return m_MasterSubmixVoice; }

public:
	FArrayPOD<int32> m_MixBuffer;
	FMusicCallback* m_pMusicCallback;
	FSubmixVoice m_MasterSubmixVoice;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;
	int m_MusicCounter;
	int m_SampleRate;
	int m_nChannels;
};
