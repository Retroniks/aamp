// ----------------------------------------------------------------
// File: submixvoice.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audioutil.h>
#include "submixvoice.h"
#include "voice.h"

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice(FSubmixVoice* pSend, int MixingSampleRate)
	: m_pCallback(nullptr)
	, m_pSend(pSend)
	, m_LinearGain(1.0f)
	, m_MixingSampleRate(MixingSampleRate)
	, m_bEnabled(true)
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
void FSubmixVoice::Mix(fp32* pBuffer, int nFrames, int nSamples, int nChannels, bool bMasterSubmix)
{
	if (!m_bEnabled)
		return;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	// Handle callback
	if (m_pCallback)
		m_pCallback->MixCallback(nFrames, m_MixingSampleRate);

	fp32* pMixBuffer = pBuffer;

	// Get sub-mix buffer if needed
	const bool bApplyGain = m_LinearGain != 1.0f;
	if (!bMasterSubmix && bApplyGain)
	{
		m_SubmixBuffer.SetNum(nSamples);
		m_SubmixBuffer.SetMemoryZero();
		pMixBuffer = m_SubmixBuffer.GetPtr();
	}

	// Mix sub-mix voices
	for (auto& SubmixVoice : m_SubmixVoices)
		SubmixVoice->Mix(pMixBuffer, nFrames, nSamples, nChannels, false);

	// Mix voices
	for (auto& Voice : m_Voices)
		Voice->Mix(pMixBuffer, nFrames, nSamples, nChannels);

	// Apply gain
	if (bApplyGain)
	{
		const fp32 LinearGain = m_LinearGain;
		const fp32* pBufferEnd = pBuffer + nSamples;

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

		//const v128 LinearGain = v128_Scalar(m_LinearGain);
		//const fp32* pBufferEnd = pBuffer + nSamples;

		//if (bMasterSubmix)
		//{
		//	while (pBuffer < pBufferEnd)
		//	{
		//		v128_Store(v128_Mul(v128_Load(pBuffer), LinearGain), pBuffer);
		//		pBuffer += 4;
		//	}
		//}
		//else
		//{
		//	while (pBuffer < pBufferEnd)
		//	{
		//		v128_Store(v128_Mul(v128_Load(pMixBuffer), LinearGain), pBuffer);
		//		pMixBuffer += 4;
		//		pBuffer += 4;
		//	}
		//}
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
