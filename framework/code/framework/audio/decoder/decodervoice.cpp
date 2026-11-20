// ----------------------------------------------------------------
// File: decodervoice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/base/io/stream.h>
#include <framework/audio/base/mixer/mixer.h>
#include "decodervoice.h"

// ----------------------------------------------------------------
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Start(FUniquePtr<FReader> Reader)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (m_Decoder.Open(Reader, m_SampleRate, m_nChannels, m_pThreadPool))
	{
		m_bPlaying = true;
		return true;
	}

	m_bPlaying = false;

	return false;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Stop()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_Decoder.Close();

	return m_bPlaying.exchange(false);
}

// ----------------------------------------------------------------
// Function:	Resume
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Resume()
{
	return false;
}

// ----------------------------------------------------------------
// Function:	Seek
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Seek(float32 NormalizedPosition)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	const uint64 nLengthFrames = m_Decoder.GetLengthFrames();
	if (!m_bPlaying || nLengthFrames == 0)
		return false;

	const float32 Position = FClamp(NormalizedPosition, 0.0f, 1.0f);
	return m_Decoder.Seek(uint64(float64(Position) * float64(nLengthFrames)));
}

// ----------------------------------------------------------------
// Function:	GetNormalizedPosition
// Description:	N/A
// ----------------------------------------------------------------
float32 FAudioDecoderVoice::GetNormalizedPosition() const
{
	const uint64 nLengthFrames = m_Decoder.GetLengthFrames();
	if (nLengthFrames == 0)
		return 0.0f;

	return FMin(float32(float64(m_Decoder.GetPositionFrames()) / float64(nLengthFrames)), 1.0f);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecoderVoice::Reset(const FAudioMixInfo& MixInfo)
{
	m_SampleRate = MixInfo.m_SampleRate;
	m_nChannels = MixInfo.m_nChannels;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDecoderVoice::Mix(const FAudioMixInfo& MixInfo, float32 OuterVolume)
{
	if (!m_Mutex.TryLock())
		return;

	if (!m_bPlaying)
	{
		m_Mutex.Unlock();
		return;
	}

	const auto DecodedAudio = m_Decoder.DecodeFrames(MixInfo.m_nFrames);

	if (DecodedAudio.m_nSamples == 0 && DecodedAudio.m_bEOF)
	{
		// Reached end
		m_bPlaying = false;
		m_Mutex.Unlock();
		return;
	}

	float32* pMixBuffer = MixInfo.m_pBuffer;

	const float32* pDecodedFrames = DecodedAudio.m_pBuffer;
	const float32* const pDecodedFramesEnd = pDecodedFrames + DecodedAudio.m_nSamples;

	// Process in blocks of 16 samples
	{
		const v128 vOuterVolume = v128::Scalar(OuterVolume);
		const float32* const pDecodedFramesEnd16 = pDecodedFrames + (DecodedAudio.m_nSamples & ~15);

		while (pDecodedFrames < pDecodedFramesEnd16)
		{
			v128::Store(v128::MulAdd(v128::Load(pDecodedFrames), vOuterVolume, v128::Load(pMixBuffer)), pMixBuffer);
			v128::Store(v128::MulAdd(v128::Load(pDecodedFrames + 4), vOuterVolume, v128::Load(pMixBuffer + 4)), pMixBuffer + 4);
			v128::Store(v128::MulAdd(v128::Load(pDecodedFrames + 8), vOuterVolume, v128::Load(pMixBuffer + 8)), pMixBuffer + 8);
			v128::Store(v128::MulAdd(v128::Load(pDecodedFrames + 12), vOuterVolume, v128::Load(pMixBuffer + 12)), pMixBuffer + 12);
			pDecodedFrames += 16;
			pMixBuffer += 16;
		}
	}

	// Process remaining samples as scalars
	F_PRAGMA_LOOP_NOVECTOR
	while (pDecodedFrames < pDecodedFramesEnd)
		*pMixBuffer++ += *pDecodedFrames++ * OuterVolume;

	m_Mutex.Unlock();
}
