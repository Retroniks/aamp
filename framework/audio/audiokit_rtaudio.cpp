// ----------------------------------------------------------------
// File: audiokit_rtaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_RTAUDIO

#include <framework/external/RtAudio/RtAudio.h>

#include <framework/base/log.h>
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "internal.h"
#include "audiokit.h"

using namespace NFramework;
using namespace NAudioKit;

namespace
{
	int16*			pOutput;
	RtAudio			m_RtAudio;
	CMixer			m_Mixer;
}

// ----------------------------------------------------------------
// Name:		AudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int AudioCallback(void *pOutputBuffer, void *pInputBuffer, uint Frames, double StreamTime, RtAudioStreamStatus Status, void *pData)
{
	NAudioKit::MixerCallback(&m_Mixer, m_pModule, (int16*)pOutputBuffer, Frames);

	pOutput = (int16 *)pOutputBuffer;

    return 0;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::Initialize(int SampleRate, int NumChannels)
{
	m_pModule = 0x0;
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = 0x0;
#endif

	CLog::Write("Initializing Audio Kit... ");

	if (NumChannels == 1 || NumChannels == 2)
		m_StreamFormat.m_NumChannels = Channels;
	else
		return false;

	// Open Stream
	m_StreamFormat.m_SampleRate = SampleRate;
	uint Frames = 256;

	try
	{
		RtAudio::StreamParameters Params;
		Params.deviceId = m_RtAudio.getDefaultOutputDevice();
		Params.nChannels = Channels;
		Params.firstChannel = 0;

		m_RtAudio.openStream(&Params, 0x0, RTAUDIO_SINT16, SampleRate, &Frames, &AudioCallback, 0x0);

		CLog::Write("OK\n");
		CLog::Write("  %i Hz, 16-bit %s, %i ms latency\n", SampleRate, Channels == 1 ? "Mono" : "Stereo", 1000 * Frames / SampleRate);
	}
	catch (...)
	{
		CLog::Write("Failed\n");
		return false;
	}

	// Initialize Mixer
	m_Mixer.Initialize(m_StreamFormat.m_SampleRate, m_StreamFormat.m_NumChannels);
	m_MixBuffer.SetLength(Frames * m_StreamFormat.m_NumChannels, 0);
	m_MixVolume = 2;

	// Start stream
	m_RtAudio.startStream();

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::Finalize()
{
	m_RtAudio.closeStream();
	m_MixBuffer.Clear();
	m_MixerChunks.DeleteAndClear();

	return true;
}

#endif
