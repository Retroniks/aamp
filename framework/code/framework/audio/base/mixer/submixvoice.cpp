// ----------------------------------------------------------------
// File: submixvoice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/audio/base/audioutil.h>
#include "submixvoice.h"
#include "voicegroup.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FSubmixVoice
// Description:	N/A
// ----------------------------------------------------------------
FSubmixVoice::FSubmixVoice(FAudioMixer* pMixer) : m_pMixer(pMixer)
{
}

// ----------------------------------------------------------------
// Function:	~FSubmixVoice
// Description:	N/A
// ----------------------------------------------------------------
FSubmixVoice::~FSubmixVoice()
{
	if (m_pSend)
		m_pSend->Remove(this);
}

// ----------------------------------------------------------------
// Function:	CreateSubmixVoice
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FSubmixVoice> FSubmixVoice::CreateSubmixVoice()
{
	FUniquePtr<FSubmixVoice> SubmixVoice(new FSubmixVoice(m_pMixer));
	SubmixVoice->m_pSend = this;
	Add(SubmixVoice);
	return SubmixVoice;
}

// ----------------------------------------------------------------
// Function:	SetPreVolumeDB
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetPreVolumeDB(float32 dB)
{
	m_VolumePre.store(FAudioUtil::ConvertdB2Linear(dB), std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	SetPostVolumeDB
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetPostVolumeDB(float32 dB)
{
	m_VolumePost.store(FAudioUtil::ConvertdB2Linear(dB), std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	SetEnabled
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetEnabled(bool bEnabled)
{
	m_bEnabled.store(bEnabled, std::memory_order_relaxed);

	if (!bEnabled)
	{
		// Locking after disabling waits for an in-progress mix and makes later mixes see the flag
		m_Mutex.Lock();
		m_Mutex.Unlock();
	}
}

// ----------------------------------------------------------------
// Function:	SetMusicCallback
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetMusicCallback(FMusicCallback* pCallback)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_pMusic = pCallback;
	m_nMusicFramesLeft = 0;
}

// ----------------------------------------------------------------
// Function:	SetDSP
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::SetDSP(const FSharedPtr<FMixerDSP>& DSP)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_DSP = DSP;
}

// ----------------------------------------------------------------
// Function:	GetDSP
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FMixerDSP> FSubmixVoice::GetDSP() const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	return m_DSP;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::Mix(const FAudioMixInfo& Context, bool bMasterSubmix)
{
	if (!m_bEnabled.load(std::memory_order_relaxed))
		return;

	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	// Check again under the lock for SetEnabled
	if (!m_bEnabled.load(std::memory_order_relaxed))
		return;

	if (m_VoiceGroups.IsEmpty() && m_SubmixVoices.IsEmpty())
		return;

	float32* pMixBuffer = Context.m_pBuffer;

	// Get sub-mix buffer if needed
	const bool bProcessDSP = m_DSP && m_DSP->IsEnabled();
	const bool bApplyPostVolume = !FMath::IsAlmostEqual(m_VolumePost.load(std::memory_order_relaxed), 1.0f);
	const bool bUseSubmixBuffer = !bMasterSubmix && (bApplyPostVolume || bProcessDSP);

	if (bUseSubmixBuffer)
	{
		m_SubmixBuffer.SetNum(Context.m_nSamples);
		m_SubmixBuffer.SetMemoryZero();
		pMixBuffer = m_SubmixBuffer.GetPtr();
	}

	FAudioMixInfo SubmixContext = Context;
	SubmixContext.m_pBuffer = pMixBuffer;

	// Mix child sub-mix voices
	for (auto& rSubmixVoice : m_SubmixVoices)
		rSubmixVoice->Mix(SubmixContext, false);

	// Mix voices and handle music callback
	if (m_pMusic)
	{
		FAudioMixInfo ContextCopy = SubmixContext;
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
		MixVoices(SubmixContext);
	}

	// Process DSP
	if (bProcessDSP)
		m_DSP->Process(SubmixContext);

	// Add the sub-mix buffer to the output or apply volume in place on the master sub-mix
	if (bUseSubmixBuffer || bApplyPostVolume)
	{
		float32* pBuffer = Context.m_pBuffer;
		const float32* pBufferEnd = pBuffer + Context.m_nSamples;
		const float32* pBufferEnd16 = pBuffer + (Context.m_nSamples & ~15);
		const float32 Volume = m_VolumePost.load(std::memory_order_relaxed);
		const v128 vVolume = v128::Scalar(Volume);

		if (bUseSubmixBuffer)
		{
			while (pBuffer < pBufferEnd16)
			{
				v128::Store(v128::MulAdd(v128::Load(pMixBuffer), vVolume, v128::Load(pBuffer)), pBuffer);
				v128::Store(v128::MulAdd(v128::Load(pMixBuffer + 4), vVolume, v128::Load(pBuffer + 4)), pBuffer + 4);
				v128::Store(v128::MulAdd(v128::Load(pMixBuffer + 8), vVolume, v128::Load(pBuffer + 8)), pBuffer + 8);
				v128::Store(v128::MulAdd(v128::Load(pMixBuffer + 12), vVolume, v128::Load(pBuffer + 12)), pBuffer + 12);
				pBuffer += 16;
				pMixBuffer += 16;
			}

			F_PRAGMA_LOOP_NOVECTOR
			while (pBuffer < pBufferEnd)
				*pBuffer++ += *pMixBuffer++ * Volume;
		}
		else
		{
			while (pBuffer < pBufferEnd16)
			{
				v128::Store(v128::Mul(v128::Load(pBuffer), vVolume), pBuffer);
				v128::Store(v128::Mul(v128::Load(pBuffer + 4), vVolume), pBuffer + 4);
				v128::Store(v128::Mul(v128::Load(pBuffer + 8), vVolume), pBuffer + 8);
				v128::Store(v128::Mul(v128::Load(pBuffer + 12), vVolume), pBuffer + 12);
				pBuffer += 16;
			}

			F_PRAGMA_LOOP_NOVECTOR
			while (pBuffer < pBufferEnd)
				*pBuffer++ *= Volume;
		}
	}
}

// ----------------------------------------------------------------
// Function:	MixVoices
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::MixVoices(const FAudioMixInfo& Context)
{
	// Mix voices
	for (auto& rVoiceGroup : m_VoiceGroups)
		rVoiceGroup->Mix(Context, m_VolumePre.load(std::memory_order_relaxed));
}

// ----------------------------------------------------------------
// Function:	MixVoices
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::MixVoices(FAudioMixInfo& rContext, uint nFrames)
{
	rContext.m_nFrames = nFrames;
	rContext.m_nSamples = nFrames * rContext.m_nChannels;

	// Mix voices
	for (auto& rVoiceGroup : m_VoiceGroups)
		rVoiceGroup->Mix(rContext, m_VolumePre.load(std::memory_order_relaxed));

	rContext.m_pBuffer += rContext.m_nSamples;
}

// ----------------------------------------------------------------
// Function:	Add
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FVoiceGroupBase* pVoiceGroup)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	F_ASSERT(m_VoiceGroups.Find(pVoiceGroup).IsInvalid());
	m_VoiceGroups.PushBack(pVoiceGroup);
}

// ----------------------------------------------------------------
// Function:	Add
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::Add(FSubmixVoice* pSubmixVoice)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	F_ASSERT(m_SubmixVoices.Find(pSubmixVoice).IsInvalid());
	m_SubmixVoices.PushBack(pSubmixVoice);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::Remove(FVoiceGroupBase* pVoiceGroup)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_VoiceGroups.RemoveSwap(pVoiceGroup);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
void FSubmixVoice::Remove(FSubmixVoice* pSubmixVoice)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_SubmixVoices.RemoveSwap(pSubmixVoice);
}
