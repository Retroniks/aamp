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
// Class:		FAudioMixInfo
// Description: N/A
// ----------------------------------------------------------------
struct FAudioMixInfo
{
	fp32* m_pBuffer = nullptr;
	fp32 m_SampleRateRcp = 0.0f;
	uint64 m_SampleRateRcpI64 = 0;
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

	// Enable or disable clip detection
	void SetClipDetection(bool bEnabled) { m_bClipDetection = bEnabled; }
	// Returns true if the output signal previously have been clipped and then resets the status
	bool ReadClipStatus() { return m_bClipStatus.Exchange(false); }

	// Returns mix info
	FAudioMixInfo& GetMixInfo() { return m_MixInfo; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return *m_MasterSubmixVoice; }

	// Create DSP effect
	template <typename T> FSharedPtr<FMixerDSP> CreateDSP();

private:
	void ClipBuffer(fp32* pBuffer, uint nSamples);
	void PurgeWeakPointers();

private:
	FUniquePtr<FSubmixVoice> m_MasterSubmixVoice;
	FArray<FWeakPtr<FMixerDSP>> m_RegisteredDSP;
	FAudioMixInfo m_MixInfo;
	FMutex m_Mutex;
	uint64 m_SampleRateFactor;

	bool m_bClipDetection;
	FAtomicBool m_bClipStatus;
};

// ----------------------------------------------------------------
// Function:	CreateDSP
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<FMixerDSP> FAudioMixer::CreateDSP()
{
	PurgeWeakPointers();

	FSharedPtr<FMixerDSP> DSP(new T);
	m_RegisteredDSP.PushBack(DSP);
	DSP->Reset(m_MixInfo);
	return DSP;
}
