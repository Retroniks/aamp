// ----------------------------------------------------------------
// File: submixvoice.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "submixvoice.h"
#include "voice.h"

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice(FSubmixVoice* pSend) : m_pSend(pSend)
{
	if (pSend)
		pSend->Add(this);
}

// ----------------------------------------------------------------
// Function:	~FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::~FSubmixVoice()
{
	if (m_pSend)
		m_pSend->Remove(this);
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FVoice* pVoice)
{
	F_ASSERT(m_Voices.Find(pVoice) == F_ARRAY_INVALID_POSITION);
	m_Voices.PushBack(pVoice);
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FSubmixVoice* pSubmixVoice)
{
	F_ASSERT(m_SubmixVoices.Find(pSubmixVoice) == F_ARRAY_INVALID_POSITION);
	m_SubmixVoices.PushBack(pSubmixVoice);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Remove(FVoice* pVoice)
{
	m_Voices.RemoveSwap(pVoice);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Remove(FSubmixVoice* pSubmixVoice)
{
	m_SubmixVoices.RemoveSwap(pSubmixVoice);
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Mix(int32* pBuffer, int nFrames, int nChannels, int MixingRate)
{
	for (auto& SubmixVoice : m_SubmixVoices)
		SubmixVoice->Mix(pBuffer, nFrames, nChannels, MixingRate);

	for (auto& Voice : m_Voices)
		Voice->Mix(pBuffer, nFrames, nChannels, MixingRate);
}
