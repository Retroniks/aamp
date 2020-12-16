// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include "envelopefollower.h"
#include "dsp.h"

class FSubmixVoice;

// Constants
const int F_AUDIO_MIXER_FRACTION_BITS = 24;
const int F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS = 32;

// ----------------------------------------------------------------
// Class:		FAudioMixerContext
// Description: N/A
// ----------------------------------------------------------------
struct FAudioMixerContext
{
	uint64 m_SampleRateRcp = 0;
	fp32* m_pBuffer = nullptr;
	uint32 m_SampleRate = 0;
	uint32 m_nFrames = 0;
	uint32 m_nSamples = 0;
	uint32 m_nChannels = 0;
	FEnvelopeFollower m_MeanSquareFollower;
};

// ----------------------------------------------------------------
// Class:		FAudioMixer
// Description: N/A
// ----------------------------------------------------------------
class FAudioMixer
{
public:
	FAudioMixer();
	~FAudioMixer();

	// Initialize mixer
	void Initialize(uint nChannels, uint SampleRate);
	// Mix audio
	void Mix(fp32* pBuffer, uint nFrames, bool bSilenceBuffer);

	// Register a DSP effect
	void RegisterDSP(const FSharedPtr<FMixerDSP>&);

	// Enable or disable clip detection
	void SetClipDetection(bool bEnabled) { m_bClipDetection = bEnabled; }
	// Returns true if the output signal previously have been clipped and then resets the status
	bool ReadClipStatus() { return m_bClipStatus.Exchange(false); }

	// Returns the sample rate
	int GetSampleRate() const { return m_Context.m_SampleRate; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return *m_MasterSubmixVoice; }

private:
	void ClipBuffer(fp32* pBuffer, uint nSamples);

private:
	FUniquePtr<FSubmixVoice> m_MasterSubmixVoice;
	FArray<FWeakPtr<FMixerDSP>> m_RegisteredDSP;
	FAudioMixerContext m_Context;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;

	bool m_bClipDetection;
	FAtomicFlag m_bClipStatus;
};
