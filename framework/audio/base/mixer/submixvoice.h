// ----------------------------------------------------------------
// File: submixvoice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include "dsp.h"

class FVoiceGroupBase;
struct FAudioMixerContext;

// ----------------------------------------------------------------
// Class:		FMusicCallback
// Description: Callback for background music playback
// ----------------------------------------------------------------
class FMusicCallback
{
public:
	virtual ~FMusicCallback() { }

	// Render music beat
	virtual void RenderBeat() pure;
	// Set tempo in beats per minute
	void SetTempo(int Tempo) { F_ASSERT(Tempo > 0); m_Tempo = Tempo; }
	// Returns the number of audio frames per beat
	uint GetFramesPerBeat(int SampleRate) const { return (SampleRate * 5 + m_Tempo) / (m_Tempo * 2); }

private:
	uint m_Tempo = 0;
};

// ----------------------------------------------------------------
// Class:		FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
class FSubmixVoice
{
public:
	FSubmixVoice();
	FSubmixVoice(FSubmixVoice& rSend);
	~FSubmixVoice();

	// Set gain in dB
	void SetGain(fp32 dB);
	// Set enable/disable flag
	void SetEnabled(bool bEnabled) { m_bEnabled = bEnabled; }
	// Set mixer callback, pass nullptr to disable
	void SetMusicCallback(FMusicCallback*);
	// Set DSP effect
	void SetDSP(const FSharedPtr<FMixerDSP>& DSP);
	// Returns the active DSP effect
	FSharedPtr<FMixerDSP> GetDSP() const;
	// Returns true if enabled
	bool IsEnabled() const { return m_bEnabled; }

	// Mix audio
	void Mix(const FAudioMixerContext&, bool bMasterSubmix);


	void Add(FVoiceGroupBase*);
	void Add(FSubmixVoice*);
	void Remove(FVoiceGroupBase*);
	void Remove(FSubmixVoice*);

private:
	void MixVoices(const FAudioMixerContext&);
	void MixVoices(FAudioMixerContext&, uint nFrames);

private:
	FSharedPtr<FMixerDSP> m_DSP;
	FArrayPOD<FSubmixVoice*> m_SubmixVoices;
	FArrayPOD<FVoiceGroupBase*> m_VoiceGroups;
	FArrayPOD<fp32> m_SubmixBuffer;
	FMusicCallback* m_pMusic = nullptr;
	FSubmixVoice* m_pSend = nullptr;
	FMutex m_Mutex;
	fp32 m_LinearGain = 1.0f;
	uint m_nMusicFramesLeft = 0;
	bool m_bEnabled = true;
};
