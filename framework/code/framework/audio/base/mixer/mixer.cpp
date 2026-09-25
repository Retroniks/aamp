// ----------------------------------------------------------------
// File: mixer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/base/memory/memory.h>
#include <framework/base/system/system.h>
#include "submixvoice.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FAudioMixer
// Description:	N/A
// ----------------------------------------------------------------
FAudioMixer::FAudioMixer()
{
	m_MasterSubmixVoice.Reset(new FSubmixVoice(this));
	m_MasterSubmixVoice->SetEnabled(true);
}

// ----------------------------------------------------------------
// Function:	~FAudioMixer
// Description:	N/A
// ----------------------------------------------------------------
FAudioMixer::~FAudioMixer()
{
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void FAudioMixer::Initialize(uint nChannels, uint SampleRate)
{
	F_ASSERT(nChannels == 2);
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_SampleClock = 0;
	m_SampleClockCounterStart = 0;

	m_MixInfo.m_nChannels = nChannels;
	m_MixInfo.m_SampleRate = SampleRate;
	m_MixInfo.m_SampleRateRcp = 1.0f / SampleRate;
	m_MixInfo.m_SampleRateRcpI64 = (uint64(1) << (F_AUDIO_MIXER_FRACTION_BITS + F_AUDIO_MIXER_SAMPLE_RATE_RCP_BITS)) / SampleRate;
	m_MixInfo.m_MeanSquareFollower.Initialize(SampleRate, 1.0f / 256.0f, 1.0f / 16.0f);

	for (auto& DSPWeakPtr : m_RegisteredDSP)
	{
		if (auto DSP = DSPWeakPtr.Lock())
			DSP->Reset(m_MixInfo);
	}
}

// ----------------------------------------------------------------
// Function:	Mix
// Description:	N/A
// ----------------------------------------------------------------
void FAudioMixer::Mix(float32* pBuffer, uint nFrames, bool bSilenceBuffer)
{
	F_ASSERT_MSG(FIsAligned<16>(pBuffer), "Buffer must be 16-byte aligned");

	const uint nSamples = nFrames * m_MixInfo.m_nChannels;

	// Flush denormals
	FCpu::Thread::SetFlags(FCpu::Thread::FLAG_FTZ);

	// Make silence
	if (bSilenceBuffer)
		FMemory::Zero(pBuffer, sizeof(*pBuffer) * nSamples);
	else
		F_ASSERT(*pBuffer == 0.0f);

	// Mix master voice
	m_MixInfo.m_pBuffer = pBuffer;
	m_MixInfo.m_nFrames = nFrames;
	m_MixInfo.m_nSamples = nSamples;
	m_MixInfo.m_SampleClock = m_SampleClock.load(std::memory_order_relaxed);
	m_MasterSubmixVoice->Mix(m_MixInfo, true);

	// Clip
	ClipBuffer(pBuffer, nSamples);

	// Update sample clock
	UpdateSampleClock(nFrames);
}

// ----------------------------------------------------------------
// Function:	UpdateSampleClock
// Description:	N/A
// ----------------------------------------------------------------
void FAudioMixer::UpdateSampleClock(uint nFrames)
{
	const uint64 SampleClock = m_SampleClock.load(std::memory_order_relaxed);
	const uint64 TickedSampleClock = SampleClock + nFrames;
	const uint64 ContinuousSampleClock = m_MixInfo.m_SampleRate * (FPlatform::GetPerformanceCounter() - m_SampleClockCounterStart.load(std::memory_order_relaxed)) / FPlatform::GetPerformanceFrequency();

	if (m_SampleClockCounterStart.load(std::memory_order_relaxed) == 0 || ContinuousSampleClock > TickedSampleClock)
		m_SampleClockCounterStart.store(FPlatform::GetPerformanceCounter() - FPlatform::GetPerformanceFrequency() * SampleClock / m_MixInfo.m_SampleRate, std::memory_order_relaxed);

	m_SampleClock.store(TickedSampleClock, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	ResetSampleClock
// Description:	N/A
// ----------------------------------------------------------------
void FAudioMixer::ResetSampleClock()
{
	m_SampleClockCounterStart.store(0, std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	GetSampleClock
// Description:	N/A
// ----------------------------------------------------------------
uint64 FAudioMixer::GetSampleClock() const
{
	const uint64 SampleClock = m_SampleClock.load(std::memory_order_relaxed);
	const uint64 ContinuousSampleClock = m_MixInfo.m_SampleRate * (FPlatform::GetPerformanceCounter() - m_SampleClockCounterStart.load(std::memory_order_relaxed)) / FPlatform::GetPerformanceFrequency();

	if (m_SampleClockCounterStart.load(std::memory_order_relaxed) == 0 || ContinuousSampleClock > SampleClock)
		return SampleClock;

	return ContinuousSampleClock;
}

// ----------------------------------------------------------------
// Function:	GetSampleClockSeconds
// Description:	N/A
// ----------------------------------------------------------------
FDuration FAudioMixer::GetSampleClockSeconds() const
{
	return FDuration::FromSecondsF64(float64(GetSampleClock()) / float64(m_MixInfo.m_SampleRate));
}

// ----------------------------------------------------------------
// Function:	ClipBuffer
// Description:	N/A
// ----------------------------------------------------------------
void FAudioMixer::ClipBuffer(float32* pBuffer, uint nSamples)
{
	const v128 One = v128::Scalar(1.0f);
	const v128 NegativeOne = v128::Scalar(-1.0f);
	const float32* pBufferEnd = pBuffer + nSamples;

	if (m_bClipDetection.load(std::memory_order_relaxed))
	{
		bool bClipping = m_bClipping.load(std::memory_order_relaxed);

		// Process in blocks of 16 samples
		{
			const float32* pBufferEnd16 = pBuffer + (nSamples & ~15);

			v128 Max = v128::Zero();
			v128 Samples;

			while (pBuffer < pBufferEnd16)
			{
				Samples = v128::Load(pBuffer);
				Max = v128::Max(Max, v128::Abs(Samples));
				v128::Store(v128::Clamp(Samples, NegativeOne, One), pBuffer);

				Samples = v128::Load(pBuffer + 4);
				Max = v128::Max(Max, v128::Abs(Samples));
				v128::Store(v128::Clamp(Samples, NegativeOne, One), pBuffer + 4);

				Samples = v128::Load(pBuffer + 8);
				Max = v128::Max(Max, v128::Abs(Samples));
				v128::Store(v128::Clamp(Samples, NegativeOne, One), pBuffer + 8);

				Samples = v128::Load(pBuffer + 12);
				Max = v128::Max(Max, v128::Abs(Samples));
				v128::Store(v128::Clamp(Samples, NegativeOne, One), pBuffer + 12);
				pBuffer += 16;
			}

			bClipping |= v128::Any(v128::CompareG(Max, One));
		}

		// Process remaining samples as scalars
		if (pBuffer < pBufferEnd)
		{
			float32 Max = 0.0f;

			F_PRAGMA_LOOP_NOVECTOR
			while (pBuffer < pBufferEnd)
			{
				float32 Sample = *pBuffer;
				Max = FMax(Max, FMath::Abs(Sample));
				FClampRef(Sample, -1.0f, 1.0f);
				*pBuffer++ = Sample;
			}

			bClipping |= Max > 1.0f;
		}

		m_bClipping.store(bClipping, std::memory_order_relaxed);
	}
	else
	{
		// Process in blocks of 16 samples
		{
			const float32* pBufferEnd16 = pBuffer + (nSamples & ~15);

			while (pBuffer < pBufferEnd16)
			{
				v128::Store(v128::Clamp(v128::Load(pBuffer), NegativeOne, One), pBuffer);
				v128::Store(v128::Clamp(v128::Load(pBuffer + 4), NegativeOne, One), pBuffer + 4);
				v128::Store(v128::Clamp(v128::Load(pBuffer + 8), NegativeOne, One), pBuffer + 8);
				v128::Store(v128::Clamp(v128::Load(pBuffer + 12), NegativeOne, One), pBuffer + 12);
				pBuffer += 16;
			}
		}

		// Process remaining samples as scalars
		F_PRAGMA_LOOP_NOVECTOR
		while (pBuffer < pBufferEnd)
		{
			float32 Sample = *pBuffer;
			FClampRef(Sample, -1.0f, 1.0f);
			*pBuffer++ = Sample;
		}
	}
}

// ----------------------------------------------------------------
// Function:	PurgeWeakPointers
// Description:	N/A
// ----------------------------------------------------------------
void FAudioMixer::PurgeWeakPointers()
{
	for (int i = m_RegisteredDSP.GetNum() - 1; i >= 0; i--)
	{
		if (!m_RegisteredDSP[i].Lock())
			m_RegisteredDSP.RemoveAtSwap(i);
	}
}
