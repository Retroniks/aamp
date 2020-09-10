// ----------------------------------------------------------------
// File: submixvoice.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include "dsp.h"

class FVoice;
struct FMixerContext;

// ----------------------------------------------------------------
// Class:		FMusicCallback
// Description: Callback for background music playback
// ----------------------------------------------------------------
class FMusicCallback
{
public:
	FMusicCallback() : m_Tempo(0) { }
	virtual ~FMusicCallback() { }

	// Render music beat
	virtual void RenderBeat() pure;
	// Set tempo in beats per minute
	void SetTempo(int Tempo) { F_ASSERT(Tempo > 0); m_Tempo = Tempo; }
	// Returns the number of audio frames per beat
	uint GetFramesPerBeat(int SampleRate) const { return (SampleRate * 5 + m_Tempo) / (m_Tempo * 2); }

private:
	uint m_Tempo;
};

// ----------------------------------------------------------------
// Class:		FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
class FSubmixVoice
{
	friend class FVoice;
	friend class FMixer;

	FSubmixVoice();

public:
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
	void Mix(const FMixerContext&, bool bMasterSubmix);

private:
	void MixVoices(const FMixerContext&);
	void MixVoices(FMixerContext&, uint nFrames);

	void Add(FVoice*);
	void Add(FSubmixVoice*);
	void Remove(FVoice*);
	void Remove(FSubmixVoice*);

private:
	FSharedPtr<FMixerDSP> m_DSP;
	FArrayPOD<FSubmixVoice*> m_SubmixVoices;
	FArrayPOD<FVoice*> m_Voices;
	FArrayPOD<fp32> m_SubmixBuffer;
	FMusicCallback* m_pMusic;
	FSubmixVoice* m_pSend;
	FMutex m_Mutex;
	fp32 m_LinearGain;
	uint m_nMusicFramesLeft;
	bool m_bEnabled;
};
