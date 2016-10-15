// ----------------------------------------------------------------
// File: submixvoice.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audioutil.h>
#include "submixvoice.h"
#include "voice.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice()
	: m_pCallback(nullptr)
	, m_pSend(nullptr)
	, m_LinearGain(1.0f)
	, m_bEnabled(true)
{
}

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice(FSubmixVoice& rSend)
	: m_pCallback(nullptr)
	, m_pSend(&rSend)
	, m_LinearGain(1.0f)
	, m_bEnabled(true)
{
	rSend.Add(this);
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
// Function:	SetGain
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetGain(fp32 dB)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_LinearGain = FAudioUtil::ConvertdB2Linear(dB);
}

// ----------------------------------------------------------------
// Function:	SetCallback
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetCallback(FMixCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_pCallback = pCallback;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Mix(const FMixerContext& Context, bool bMasterSubmix)
{
	if (!m_bEnabled)
		return;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	// Handle callback
	if (m_pCallback)
		m_pCallback->MixCallback(Context.m_nFrames, Context.m_SampleRate);

	fp32* pMixBuffer = Context.m_pBuffer;

	// Get sub-mix buffer if needed
	const bool bApplyGain = m_LinearGain != 1.0f;
	if (!bMasterSubmix && bApplyGain)
	{
		m_SubmixBuffer.SetNum(Context.m_nSamples);
		m_SubmixBuffer.SetMemoryZero();
		pMixBuffer = m_SubmixBuffer.GetPtr();
	}

	// Mix sub-mix voices
	for (auto& SubmixVoice : m_SubmixVoices)
		SubmixVoice->Mix(Context, false);

	// Mix voices
	for (auto& Voice : m_Voices)
		Voice->Mix(Context);

	// Apply gain
	if (bApplyGain)
	{
		fp32* pBuffer = Context.m_pBuffer;
		const fp32* pBufferEnd = pBuffer + Context.m_nSamples;
		const fp32 LinearGain = m_LinearGain;

		if (bMasterSubmix)
		{
			while (pBuffer < pBufferEnd)
				*pBuffer++ *= LinearGain;
		}
		else
		{
			while (pBuffer < pBufferEnd)
				*pBuffer++ = *pMixBuffer++ * LinearGain;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FVoice* pVoice)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	F_ASSERT(m_Voices.Find(pVoice) == F_ARRAY_INVALID_POSITION);
	m_Voices.PushBack(pVoice);
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FSubmixVoice* pSubmixVoice)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	F_ASSERT(m_SubmixVoices.Find(pSubmixVoice) == F_ARRAY_INVALID_POSITION);
	m_SubmixVoices.PushBack(pSubmixVoice);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Remove(FVoice* pVoice)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_Voices.RemoveSwap(pVoice);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Remove(FSubmixVoice* pSubmixVoice)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_SubmixVoices.RemoveSwap(pSubmixVoice);
}
