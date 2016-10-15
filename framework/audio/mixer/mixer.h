// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/concurrency/mutex.h>
#include "envelopefollower.h"

class FVoice;
class FSubmixVoice;

// Constants
const int F_MIXER_FRACTION_BITS = 24;
const int F_MIXER_FRACTION_MASK = (1UL << F_MIXER_FRACTION_BITS) - 1;
const int F_MIXER_SAMPLE_RATE_RCP_BITS = 32;

// ----------------------------------------------------------------
// Class:		FMixerContext
// Description: N/A
// ----------------------------------------------------------------
struct FMixerContext
{
	uint64 m_SampleRateRcp;
	fp32* m_pBuffer;
	int32 m_SampleRate;
	int32 m_nFrames;
	int32 m_nSamples;
	int32 m_nChannels;
	FEnvelopeFollower m_EnvelopeFollower;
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

	// Returns the sample rate
	int GetSampleRate() const { return m_Context.m_SampleRate; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return *m_MasterSubmixVoice; }

#ifdef F_ENABLE_PROFILE
	uint64 GetProfileCounter() const;
#endif

public:
	FUniquePtr<FSubmixVoice> m_MasterSubmixVoice;
	FMixerContext m_Context;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;
	int m_nChannels;

#ifdef F_ENABLE_PROFILE
	uint64 m_ProfileCounter;
#endif
};
