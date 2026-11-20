// ----------------------------------------------------------------
// File: submixvoice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/types/uniqueptr.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include "mixer.h"
#include "dsp.h"

class FAudioMixer;
struct FAudioMixInfo;

class FVoiceGroupBase;
template <typename T> class FVoiceGroup;

// ----------------------------------------------------------------
// Class:		FMusicCallback
// Description:	Callback for background music playback
// ----------------------------------------------------------------
class FMusicCallback
{
public:
	virtual ~FMusicCallback() { }

	// Render music beat
	virtual void RenderBeat(uint64 SampleClock) pure;
	// Set tempo in beats per minute with a fraction in 1/256 beats per minute
	void SetTempo(int Tempo, int Fraction = 0) { F_ASSERT(Tempo > 0); m_Tempo = Tempo << 8 | Fraction; }
	// Returns the number of audio frames per beat
	uint GetFramesPerBeat(int SampleRate) const { return uint((uint64(SampleRate) * 5 * 256 + m_Tempo) / (m_Tempo * 2)); }

private:
	uint m_Tempo = 120 << 8;			// Beats per minute with 8 fraction bits
};

// ----------------------------------------------------------------
// Class:		FSubmixVoice
// Description:	N/A
// ----------------------------------------------------------------
class FSubmixVoice
{
	friend class FAudioMixer;
	template <typename T> friend class FVoiceGroup;

	FSubmixVoice(FAudioMixer*);

public:
	~FSubmixVoice();

	// Create new submix voice sending to this
	FUniquePtr<FSubmixVoice> CreateSubmixVoice();
	// Create voices (forwards constructor args to every voice)
	template <typename T, typename... TArgs> FUniquePtr<FVoiceGroup<T>> CreateVoices(int nMaxVoices, TArgs&&... Args);

	// Set volume in dB applied after the DSP (thread-safe)
	void SetPostVolumeDB(float32 dB);
	// Set enable/disable flag (thread-safe)
	void SetEnabled(bool bEnabled);
	// Set mixer callback, pass nullptr to disable (thread-safe)
	void SetMusicCallback(FMusicCallback*);
	// Set DSP effect (thread-safe)
	void SetDSP(const FSharedPtr<FMixerDSP>& DSP);
	// Returns the active DSP effect
	FSharedPtr<FMixerDSP> GetDSP() const;
	// Returns true if enabled (thread-safe)
	bool IsEnabled() const;

	// Mix audio
	void Mix(const FAudioMixInfo&, bool bMasterSubmix);

private:
	void MixVoices(const FAudioMixInfo&);
	void MixVoices(FAudioMixInfo&, uint nFrames);

	void Add(FSubmixVoice*);
	void Add(FVoiceGroupBase*);
	void Remove(FSubmixVoice*);
	void Remove(FVoiceGroupBase*);

private:
	FAudioMixer* m_pMixer = nullptr;
	FSharedPtr<FMixerDSP> m_DSP;
	FArray<FSubmixVoice*> m_SubmixVoices;
	FArray<FVoiceGroupBase*> m_VoiceGroups;
	FArray<float32, 16> m_SubmixBuffer;
	FMusicCallback* m_pMusic = nullptr;
	FSubmixVoice* m_pSend = nullptr;
	FMutex m_Mutex;
	std::atomic<float32> m_VolumePost = 1.0f;
	bool m_bEnabled = false;
	uint m_nMusicFramesLeft = 0;
};

// ----------------------------------------------------------------
// Function:	CreateVoices
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename... TArgs>
FUniquePtr<FVoiceGroup<T>> FSubmixVoice::CreateVoices(int nMaxVoices, TArgs&&... Args)
{
	FUniquePtr<FVoiceGroup<T>> VoiceGroup(new FVoiceGroup<T>(m_pMixer->GetMixInfo(), nMaxVoices, *this, std::forward<TArgs>(Args)...));
	Add(VoiceGroup);
	return VoiceGroup;
}
