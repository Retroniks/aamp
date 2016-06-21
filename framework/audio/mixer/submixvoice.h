// ----------------------------------------------------------------
// File: submixvoice.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>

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

	void Mix(int32* pBuffer, int nFrames, int nChannels);

private:
	void Add(FVoice*); 
	void Add(FSubmixVoice*);
	void Remove(FVoice*);
	void Remove(FSubmixVoice*);

private:
	FArrayPOD<FVoice*> m_Voices;
	FArrayPOD<FSubmixVoice*> m_SubmixVoices;
	FSubmixVoice* m_pSend;
};
