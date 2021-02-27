// ----------------------------------------------------------------
// File: submixvoice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audioutil.h>
#include "submixvoice.h"
#include "voicegroup.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice(FAudioMixer* pMixer) : m_pMixer(pMixer)
{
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
// Function:	CreateSubmixVoice
// Description: N/A
// ----------------------------------------------------------------
FUniquePtr<FSubmixVoice> FSubmixVoice::CreateSubmixVoice()
{
	FUniquePtr<FSubmixVoice> SubmixVoice(new FSubmixVoice(m_pMixer));
	Add(SubmixVoice);
	return SubmixVoice;
}

// ----------------------------------------------------------------
// Function:	SetPreVolumeDB
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetPreVolumeDB(fp32 dB)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_VolumePre = FAudioUtil::ConvertdB2Linear(dB);
}

// ----------------------------------------------------------------
// Function:	SetPostVolumeDB
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetPostVolumeDB(fp32 dB)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_VolumePost = FAudioUtil::ConvertdB2Linear(dB);
}

// ----------------------------------------------------------------
// Function:	SetEnabled
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetEnabled(bool bEnabled)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_bEnabled = bEnabled;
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
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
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
void FSubmixVoice::Mix(const FAudioMixInfo& Context, bool bMasterSubmix)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (!m_bEnabled)
		return;

	if (m_VoiceGroups.IsEmpty() && m_SubmixVoices.IsEmpty())
		return;

	fp32* pMixBuffer = Context.m_pBuffer;

	// Get sub-mix buffer if needed
	const bool bProcessDSP = m_DSP && m_DSP->IsEnabled();
	const bool bApplyPostVolume = !FMath::AlmostEqual(m_VolumePost, 1.0f);
	const bool bUseSubmixBuffer = !bMasterSubmix && (bApplyPostVolume || bProcessDSP);

	if (bUseSubmixBuffer)
	{
		m_SubmixBuffer.SetNum(Context.m_nSamples);
		m_SubmixBuffer.SetMemoryZero();
		pMixBuffer = m_SubmixBuffer.GetPtr();
	}

	// Mix child sub-mix voices
	for (auto& rSubmixVoice : m_SubmixVoices)
		rSubmixVoice->Mix(Context, false);

	// Mix voices and handle music callback
	if (m_pMusic)
	{
		FAudioMixInfo ContextCopy = Context;
		uint nFramesLeft = Context.m_nFrames;
		uint nMusicFramesLeft = m_nMusicFramesLeft;

		while (nFramesLeft)
		{
			if (nMusicFramesLeft == 0)
			{
				m_pMusic->RenderBeat(ContextCopy.m_SampleClock);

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
				ContextCopy.m_SampleClock += nMixFrames;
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
		FAudioMixInfo SubmixContext = Context;
		SubmixContext.m_pBuffer = pMixBuffer;
		m_DSP->Process(SubmixContext);
	}

	// Apply volume
	if (bApplyPostVolume)
	{
		fp32* pBuffer = Context.m_pBuffer;
		const fp32* pBufferEnd = pBuffer + Context.m_nSamples;
		const fp32 Volume = m_VolumePost;

		if (bMasterSubmix)
		{
			while (pBuffer < pBufferEnd)
				*pBuffer++ *= Volume;
		}
		else
		{
			while (pBuffer < pBufferEnd)
				*pBuffer++ = *pMixBuffer++ * Volume;
		}
	}
}

// ----------------------------------------------------------------
// Function:	MixVoices
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::MixVoices(const FAudioMixInfo& Context)
{
	// Mix voices
	for (auto& rVoiceGroup : m_VoiceGroups)
		rVoiceGroup->Mix(Context, m_VolumePre);
}

// ----------------------------------------------------------------
// Function:	MixVoices
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::MixVoices(FAudioMixInfo& rContext, uint nFrames)
{
	rContext.m_nFrames = nFrames;
	rContext.m_nSamples = nFrames * rContext.m_nChannels;

	// Mix voices
	for (auto& rVoiceGroup : m_VoiceGroups)
		rVoiceGroup->Mix(rContext, m_VolumePre);

	rContext.m_pBuffer += rContext.m_nSamples;
}

// ----------------------------------------------------------------
// Function:	Add
// Description: N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FVoiceGroupBase* pVoiceGroup)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	F_ASSERT(m_VoiceGroups.Find(pVoiceGroup) == F_ARRAY_INVALID_POSITION);
	m_VoiceGroups.PushBack(pVoiceGroup);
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
void FSubmixVoice::Remove(FVoiceGroupBase* pVoiceGroup)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_VoiceGroups.RemoveSwap(pVoiceGroup);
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
