// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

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
	void Initialize(int nChannels, int SampleRate);
	// Mix audio
	void Mix(fp32* pBuffer, int nFrames);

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

#ifdef F_ENABLE_PROFILE
	void GetProfileData(uint64& rMixCounter, uint64& rMusicCounter) const;
#endif

public:
	FMusicCallback* m_pMusicCallback;
	FSubmixVoice m_MasterSubmixVoice;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;
	int m_MusicCounter;
	int m_SampleRate;
	int m_nChannels;

#ifdef F_ENABLE_PROFILE
	uint64 m_ProfileMixCounter;
	uint64 m_ProfileMusicCounter;
#endif
};
