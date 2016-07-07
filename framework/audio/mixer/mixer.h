// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/mutex.h>
#include "submixvoice.h"

class FVoice;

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

	// Returns the sample rate
	int GetSampleRate() const { return m_SampleRate; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return *m_MasterSubmixVoice; }

#ifdef F_ENABLE_PROFILE
	uint64 GetProfileCounter() const;
#endif

public:
	FUniquePtr<FSubmixVoice> m_MasterSubmixVoice;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;
	int m_SampleRate;
	int m_nChannels;

#ifdef F_ENABLE_PROFILE
	uint64 m_ProfileCounter;
#endif
};
