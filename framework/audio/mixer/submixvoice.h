// ----------------------------------------------------------------
// File: submixvoice.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>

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
// Class:		FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
class FSubmixVoice
{
	F_DISALLOW_COPY_AND_ASSIGN(FSubmixVoice);

	friend class FMixer;
	friend class FVoice;

	FSubmixVoice(FSubmixVoice* pSend, int MixingSampleRate);

public:
	~FSubmixVoice();

	// Set gain in dB
	void SetGain(fp32 dB);
	// Set enable/disable flag
	void SetEnabled(bool bEnabled) { m_bEnabled = bEnabled; }
	// Set mixer callback, pass nullptr to disable
	void SetCallback(FMixerCallback*);
	// Returns true if enabled
	bool IsEnabled() const { return m_bEnabled; }

	// Mix audio
	void Mix(fp32* pBuffer, int nFrames, int nSamples, int nChannels, bool bMasterSubmix);

private:
	void Add(FVoice*); 
	void Add(FSubmixVoice*);
	void Remove(FVoice*);
	void Remove(FSubmixVoice*);

private:
	FArrayPOD<FSubmixVoice*> m_SubmixVoices;
	FArrayPOD<FVoice*> m_Voices;
	FArrayPOD<fp32> m_SubmixBuffer;
	FMixerCallback* m_pCallback;
	FSubmixVoice* m_pSend;
	FMutex m_Mutex;
	fp32 m_LinearGain;
	int m_MixingSampleRate;
	bool m_bEnabled;
};
