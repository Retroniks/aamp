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
// Class:		FMixerCallback
// Description: Callback for background music playback etc
// ----------------------------------------------------------------
class FMixerCallback
{
public:
	virtual ~FMixerCallback() { }
	// Return true to update profile data, false to skip
	virtual bool MixCallback(int nFrames, int SampleRate) pure;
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
	// Set callback, nullptr to disable
	void SetCallback(FMixerCallback*);

	// Returns the sample rate
	int GetSampleRate() const { return m_SampleRate; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return m_MasterSubmixVoice; }

#ifdef F_ENABLE_PROFILE
	void GetProfileData(uint64& rMixCounter, uint64& rMusicCounter) const;
#endif

public:
	FMixerCallback* m_pCallback;
	FSubmixVoice m_MasterSubmixVoice;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;
	int m_SampleRate;
	int m_nChannels;

#ifdef F_ENABLE_PROFILE
	uint64 m_ProfileMixCounter;
	uint64 m_ProfileCallbackCounter;
#endif
};
