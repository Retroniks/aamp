// ----------------------------------------------------------------
// File: decodervoice.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/stream.h>
#include <framework/audio/base/mixer/mixer.h>
#include "decodervoice.h"

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Start(FUniquePtr<FReader> Reader)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (m_Decoder.Open(Reader, m_SampleRate, m_nChannels))
	{
		m_bPlaying = true;
		return true;
	}

	m_bPlaying = false;

	return false;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Stop()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	m_Decoder.Close();

	return FExchange(m_bPlaying, false);
}

// ----------------------------------------------------------------
// Function:	Resume
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDecoderVoice::Resume()
{
	return false;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FAudioDecoderVoice::Reset(const FAudioMixInfo& MixInfo)
{
	m_SampleRate = MixInfo.m_SampleRate;
	m_nChannels = MixInfo.m_nChannels;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FAudioDecoderVoice::Mix(const FAudioMixInfo& MixInfo, fp32 OuterVolume)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	if (!m_bPlaying)
		return;

	const auto DecodedAudio = m_Decoder.DecodeFrames(MixInfo.m_nFrames);

	if (DecodedAudio.m_nSamples == 0 && DecodedAudio.m_bEOF)
	{
		// Reached end
		m_bPlaying = false;
		return;
	}

	fp32* pMixBuffer = MixInfo.m_pBuffer;
	fp32* pDecodedFrames = DecodedAudio.m_pBuffer;
	fp32 const* const pDecodedFramesEnd = pDecodedFrames + DecodedAudio.m_nSamples;

	while (pDecodedFrames < pDecodedFramesEnd)
		*pMixBuffer++ += *pDecodedFrames++ * OuterVolume;
}
