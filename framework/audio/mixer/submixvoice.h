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
// Class:		FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
class FSubmixVoice
{
	F_DISALLOW_COPY_AND_ASSIGN(FSubmixVoice);

	friend class FMixer;
	friend class FVoice;

	FSubmixVoice(FSubmixVoice* pSend);

public:
	~FSubmixVoice();

	// Set gain in dB
	void SetGain(fp32 dB);
	// Set enable/disable flag
	void SetEnabled(bool bEnabled) { m_bEnabled = bEnabled; }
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
	FSubmixVoice* m_pSend;
	FMutex m_Mutex;
	fp32 m_LinearGain;
	bool m_bEnabled;
};
