// ----------------------------------------------------------------
// File: submixvoice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include "submixvoice.h"
#include "voice.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice()
	: m_pMusic(nullptr)
	, m_pSend(nullptr)
	, m_LinearGain(1.0f)
	, m_nMusicFramesLeft(0)
	, m_bEnabled(true)
{
}

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice(FSubmixVoice& rSend)
	: m_pMusic(nullptr)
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
// Function:	SetMusicCallback
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetMusicCallback(FMusicCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_pMusic = pCallback;
	m_nMusicFramesLeft = 0;
}

// ----------------------------------------------------------------
// Function:	SetDSP
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetDSP(const FSharedPtr<FMixerDSP>& DSP)
{
	m_DSP = DSP;
}

// ----------------------------------------------------------------
// Function:	GetDSP
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FMixerDSP> FSubmixVoice::GetDSP() const
{
	return m_DSP;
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

	fp32* pMixBuffer = Context.m_pBuffer;

	// Get sub-mix buffer if needed
	const bool bApplyGain = !FMath::AlmostEqual(m_LinearGain, 1.0f);
	const bool bProcessDSP = m_DSP && m_DSP->IsEnabled();
	const bool bUseSubmixBuffer = !bMasterSubmix && (bApplyGain || bProcessDSP);

	if (bUseSubmixBuffer)
	{
		m_SubmixBuffer.SetNum(Context.m_nSamples);
		m_SubmixBuffer.SetMemoryZero();
		pMixBuffer = m_SubmixBuffer.GetPtr();
	}

	// Mix voices and handle music callback
	if (m_pMusic)
	{
		FMixerContext ContextCopy = Context;
		uint nFramesLeft = Context.m_nFrames;
		uint nMusicFramesLeft = m_nMusicFramesLeft;

		while (nFramesLeft)
		{
			if (nMusicFramesLeft == 0)
			{
				m_pMusic->RenderBeat();

				if (m_pMusic)
					nMusicFramesLeft = m_pMusic->GetFramesPerBeat(Context.m_SampleRate);
				else
					nMusicFramesLeft = nFramesLeft;
			}
			else
			{
				const uint nMixFrames = FMin(nFramesLeft, nMusicFramesLeft);
				nFramesLeft -= nMixFrames;
				nMusicFramesLeft -= nMixFrames;
				MixVoices(ContextCopy, nMixFrames);
			}
		}

		m_nMusicFramesLeft = nMusicFramesLeft;
	}
	else
	{
		MixVoices(Context);
	}

	// Process DSP
	if (bProcessDSP)
	{
		FMixerContext SubmixContext = Context;
		SubmixContext.m_pBuffer = pMixBuffer;
		m_DSP->Process(SubmixContext);
	}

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
// Function:	MixVoices
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::MixVoices(const FMixerContext& Context)
{
	// Mix sub-mix voices
	for (auto& rSubmixVoice : m_SubmixVoices)
		rSubmixVoice->Mix(Context, false);

	// Mix voices
	for (auto& rVoice : m_Voices)
		rVoice->Mix(Context);
}

// ----------------------------------------------------------------
// Function:	MixVoices
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::MixVoices(FMixerContext& rContext, uint nFrames)
{
	rContext.m_nFrames = nFrames;
	rContext.m_nSamples = nFrames * rContext.m_nChannels;

	// Mix sub-mix voices
	for (auto& rSubmixVoice : m_SubmixVoices)
		rSubmixVoice->Mix(rContext, false);

	// Mix voices
	for (auto& rVoice : m_Voices)
		rVoice->Mix(rContext);

	rContext.m_pBuffer += rContext.m_nSamples;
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
