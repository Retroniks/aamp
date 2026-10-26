// ----------------------------------------------------------------
// File: mixer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/time/time.h>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include "envelopefollower.h"
#include "dsp.h"

class FSubmixVoice;

// Constants
inline constexpr int F_AUDIO_MIXER_FRACTION_BITS = 24;
inline constexpr int F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS = 32;

// ----------------------------------------------------------------
// Class:		FAudioMixInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FAudioMixInfo
{
	float32* m_pBuffer = nullptr;
	float32 m_SampleRateRcp = 0.0f;
	uint64 m_SampleRateRcpI64 = 0;
	uint32 m_SampleRate = 0;
	uint32 m_nFrames = 0;
	uint32 m_nSamples = 0;
	uint32 m_nChannels = 0;
	uint64 m_SampleClock = 0;
	FEnvelopeFollower m_MeanSquareFollower;
};

// ----------------------------------------------------------------
// Class:		FAudioMixer
// Description:	N/A
// ----------------------------------------------------------------
class FAudioMixer
{
public:
	FAudioMixer();
	~FAudioMixer();

	// Initialize mixer
	void Initialize(uint nChannels, uint SampleRate);
	// Mix audio
	void Mix(float32* pBuffer, uint nFrames, bool bSilenceBuffer);

	// Enable or disable clip detection (thread-safe)
	void SetClipDetection(bool bEnabled);
	// Returns true if the output signal previously have been clipped and then resets the status (thread-safe)
	bool ReadClipStatus();

	void ResetSampleClock();
	// Returns sample clock in samples
	uint64 GetSampleClock() const;
	// Returns sample clock in seconds
	FDuration GetSampleClockSeconds() const;

	// Returns mix info
	FAudioMixInfo& GetMixInfo() { return m_MixInfo; }
	// Returns the master sub-mix voice
	FSubmixVoice& GetMasterSubmixVoice() { return *m_MasterSubmixVoice; }

	// Create DSP effect (forwards constructor args)
	template <typename T, typename... TArgs> FSharedPtr<FMixerDSP> CreateDSP(TArgs&&... Args);

private:
	void ClipBuffer(float32* pBuffer, uint nSamples);
	void PurgeWeakPointers();
	void UpdateSampleClock(uint nFrames);

private:
	FUniquePtr<FSubmixVoice> m_MasterSubmixVoice;
	FArray<FWeakPtr<FMixerDSP>> m_RegisteredDSP;
	FAudioMixInfo m_MixInfo;
	FMutex m_Mutex;

	std::atomic<bool> m_bClipDetection = false;
	std::atomic<bool> m_bClipping = false;
	std::atomic<uint64> m_SampleClock = 0;
	std::atomic<uint64> m_SampleClockCounterStart = 0;
};

// ----------------------------------------------------------------
// Function:	SetClipDetection
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE void FAudioMixer::SetClipDetection(bool bEnabled)
{
	m_bClipping.store(false, std::memory_order_relaxed);
	m_bClipDetection.store(bEnabled, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ReadClipStatus
// Description:	N/A
// ----------------------------------------------------------------
F_INLINE bool FAudioMixer::ReadClipStatus()
{
	return m_bClipping.exchange(false, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	CreateDSP
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename... TArgs>
FSharedPtr<FMixerDSP> FAudioMixer::CreateDSP(TArgs&&... Args)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	PurgeWeakPointers();

	FSharedPtr<FMixerDSP> DSP(new T(std::forward<TArgs>(Args)...));
	m_RegisteredDSP.PushBack(DSP);
	DSP->Reset(m_MixInfo);
	return DSP;
}
